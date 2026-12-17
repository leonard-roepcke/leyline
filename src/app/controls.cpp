#include <algorithm>
#include <cmath>

#include "app/actions.hpp"
#include "app/app.hpp"
#include "render/layout.hpp"
#include "render/menu.hpp"
#include "render/palette.hpp"

namespace ley {

static Ui holdSlot(Ui ui, int index) {
    if (ui.slot == index) {
        ui.slot.reset();
        return ui;
    }
    ui.slot = index;
    if (hotItem(index).kind == Kind::Glyph) {
        ui.forgeSlot = hotItem(index).slot;
    }
    return ui;
}

static Ui selectSlot(Ui ui, const World& world) {
    for (int i = 0; i < hotbarSlots; ++i) {
        if (IsKeyPressed(hotKey(i)) && slotUnlocked(world, i)) {
            ui = holdSlot(ui, i);
        }
    }
    return ui;
}

static bool shiftDown() {
    return IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT);
}

static Ui pressEscape(Ui ui) {
    if (ui.forge) {
        ui.forge = false;
    } else {
        ui.slot.reset();
    }
    return ui;
}

static float wheelZoom(float zoom) {
    const float wheel = GetMouseWheelMove();
    if (wheel == 0.0F) {
        return zoom;
    }
    return std::clamp(zoom * (wheel > 0 ? 1.1F : 0.9F), 0.7F, 2.2F);
}

Ui handleKeys(Ui ui, const World& world) {
    ui = selectSlot(ui, world);
    if (IsKeyPressed(KEY_R)) {
        ui.dir = shiftDown() ? rotateCcw(ui.dir) : rotateCw(ui.dir);
    }
    if (IsKeyPressed(KEY_TAB) || IsKeyPressed(KEY_E)) {
        ui.forge = !ui.forge;
    }
    if (IsKeyPressed(KEY_X)) {
        ui.slot.reset();
    }
    if (IsKeyPressed(KEY_ESCAPE)) {
        ui = pressEscape(ui);
    }
    ui.zoom = wheelZoom(ui.zoom);
    return ui;
}

Camera2D cameraFor(const World& world, const Ui& ui, Vector2 screen) {
    Camera2D camera{};
    camera.offset = {screen.x / 2.0F, screen.y / 2.0F};
    camera.target = toPx(world.player);
    camera.zoom = ui.zoom;
    return camera;
}

static Vec moveVector() {
    Vec move;
    move.px += IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT) ? 1.0F : 0.0F;
    move.px -= IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT) ? 1.0F : 0.0F;
    move.py += IsKeyDown(KEY_S) || IsKeyDown(KEY_DOWN) ? 1.0F : 0.0F;
    move.py -= IsKeyDown(KEY_W) || IsKeyDown(KEY_UP) ? 1.0F : 0.0F;
    return move;
}

static Tile mouseTile(const Camera2D& camera) {
    const Vector2 world = GetScreenToWorld2D(GetMousePosition(), camera);
    return {static_cast<int>(std::floor(world.x / tilePx)),
            static_cast<int>(std::floor(world.y / tilePx))};
}

static bool overHud(Vector2 screen) {
    const Vector2 mouse = GetMousePosition();
    if (buttonHit(clockButton(screen.x, screen.y), mouse.x, mouse.y)) {
        return true;
    }
    const Rectangle first = hotbarRect(0, screen);
    const Rectangle last = hotbarRect(hotbarSlots - 1, screen);
    return CheckCollisionPointRec(
        mouse, {first.x - 12, first.y - 12, last.x + last.width - first.x + 24, first.height + 24});
}

static Controls forgeClick(const World& world, Controls controls, Vector2 screen) {
    const Vector2 mouse = GetMousePosition();
    Ui& ui = controls.ui;
    const Recipe& recipe = world.recipes[static_cast<std::size_t>(ui.forgeSlot)];
    for (int slot = 0; slot < glyphSlots; ++slot) {
        if (CheckCollisionPointRec(mouse, forgeTab(slot, screen))) {
            ui.forgeSlot = slot;
            ui.slot = hotIndex(Kind::Glyph, slot);
        }
    }
    for (int cell = 0; cell < recipeCells; ++cell) {
        if (CheckCollisionPointRec(mouse, forgeCell(cell, screen))) {
            controls.input.edits.push_back({ui.forgeSlot, cell, Rune::None});
        }
    }
    const auto empty = std::ranges::find(recipe, Rune::None);
    for (int i = 0; i < paletteSize && empty != recipe.end(); ++i) {
        if (CheckCollisionPointRec(mouse, forgePalette(i, screen))) {
            controls.input.edits.push_back(
                {ui.forgeSlot, static_cast<int>(empty - recipe.begin()), paletteRune(i)});
        }
    }
    if (!CheckCollisionPointRec(mouse, forgePanel(screen))) {
        ui.forge = false;
    }
    return controls;
}

static Controls hotbarClick(const World& world, Controls controls, Vector2 screen) {
    for (int i = 0; i < hotbarSlots; ++i) {
        if (CheckCollisionPointRec(GetMousePosition(), hotbarRect(i, screen)) &&
            slotUnlocked(world, i)) {
            controls.ui = holdSlot(controls.ui, i);
        }
    }
    return controls;
}

static Ui pipette(Ui ui, const World& world, Tile tile) {
    const Structure* structure = structureAt(world, tile);
    if (structure == nullptr) {
        ui.slot.reset();
        return ui;
    }
    ui.slot = hotIndex(structure->kind, structure->slot);
    ui.dir = structure->dir;
    if (structure->kind == Kind::Glyph) {
        ui.forgeSlot = structure->slot;
    }
    return ui;
}

static Controls dragStroke(Controls controls, Tile tile, Kind kind) {
    if (!controls.drag.lastBuild || *controls.drag.lastBuild == tile) {
        return controls;
    }
    const Stroke stroke = strokeOf(kind, *controls.drag.lastBuild, tile, controls.ui.dir);
    controls.input.place.insert(controls.input.place.end(), stroke.place.begin(),
                                stroke.place.end());
    controls.ui.dir = stroke.dir;
    controls.drag.lastBuild = tile;
    return controls;
}

static Controls buildAction(Controls controls, Tile tile) {
    if (!IsMouseButtonDown(MOUSE_BUTTON_LEFT) || !controls.ui.slot) {
        controls.drag.lastBuild.reset();
        return controls;
    }
    const HotItem item = hotItem(*controls.ui.slot);
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        controls.input.place.push_back({tile, item.kind, controls.ui.dir, item.slot, item.element});
        controls.drag.lastBuild = tile;
        return controls;
    }
    if (item.kind != Kind::Path && item.kind != Kind::Wall) {
        return controls;
    }
    return dragStroke(std::move(controls), tile, item.kind);
}

static Controls removeAction(Controls controls, Tile tile) {
    if (!IsMouseButtonDown(MOUSE_BUTTON_RIGHT)) {
        controls.drag.lastRemove.reset();
        return controls;
    }
    if (controls.drag.lastRemove == tile) {
        return controls;
    }
    const std::vector<Tile> tiles = controls.drag.lastRemove
                                        ? tileLine(*controls.drag.lastRemove, tile)
                                        : std::vector<Tile>{tile};
    controls.input.removals.insert(controls.input.removals.end(), tiles.begin(), tiles.end());
    controls.drag.lastRemove = tile;
    return controls;
}

Controls gatherInput(const World& world, Ui ui, Drag drag, const Camera2D& camera, Vector2 screen) {
    Controls controls{Input{}, ui, drag};
    controls.input.move = ui.forge ? Vec{} : moveVector();
    const bool clicked = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
    if (ui.forge) {
        controls.drag = Drag{};
        return clicked ? forgeClick(world, std::move(controls), screen) : controls;
    }
    if (overHud(screen)) {
        controls.drag = Drag{};
        return clicked ? hotbarClick(world, std::move(controls), screen) : controls;
    }
    const Tile tile = mouseTile(camera);
    if (IsKeyPressed(KEY_Q)) {
        controls.ui = pipette(controls.ui, world, tile);
    }
    controls = buildAction(std::move(controls), tile);
    return removeAction(std::move(controls), tile);
}

std::optional<Ghost> ghostAt(const World& world, const Ui& ui, const Camera2D& camera,
                             Vector2 screen) {
    if (ui.forge || !ui.slot || overHud(screen) || !slotUnlocked(world, *ui.slot)) {
        return std::nullopt;
    }
    const HotItem item = hotItem(*ui.slot);
    const Placement placement{mouseTile(camera), item.kind, ui.dir, item.slot, item.element};
    return Ghost{placement, canPlace(world, placement),
                 world.essence >= placementCost(world, placement)};
}

} // namespace ley
