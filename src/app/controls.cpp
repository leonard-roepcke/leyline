#include <algorithm>
#include <cmath>

#include "app/app.hpp"
#include "render/layout.hpp"
#include "render/palette.hpp"

namespace ley {

static Ui selectSlot(Ui ui, const World& world) {
    for (int i = 0; i < hotbarSlots; ++i) {
        if (IsKeyPressed(KEY_ONE + i) && slotUnlocked(world, i)) {
            ui.slot = i;
            if (hotItem(i).kind == Kind::Glyph) {
                ui.forgeSlot = hotItem(i).slot;
            }
        }
    }
    return ui;
}

Ui handleKeys(Ui ui, const World& world) {
    ui = selectSlot(ui, world);
    if (IsKeyPressed(KEY_R)) {
        ui.dir = rotateCw(ui.dir);
    }
    if (IsKeyPressed(KEY_TAB) || IsKeyPressed(KEY_F)) {
        ui.forge = !ui.forge;
    }
    if (IsKeyPressed(KEY_ESCAPE)) {
        ui.forge = false;
    }
    const float wheel = GetMouseWheelMove();
    if (wheel != 0.0F) {
        ui.zoom = std::clamp(ui.zoom * (wheel > 0 ? 1.1F : 0.9F), 0.5F, 2.2F);
    }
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
            ui.slot = 6 + slot;
        }
    }
    for (int cell = 0; cell < recipeCells; ++cell) {
        if (CheckCollisionPointRec(mouse, forgeCell(cell, screen))) {
            controls.input.edit = RecipeEdit{ui.forgeSlot, cell, Rune::None};
        }
    }
    const auto empty = std::ranges::find(recipe, Rune::None);
    for (int i = 0; i < paletteSize && empty != recipe.end(); ++i) {
        if (CheckCollisionPointRec(mouse, forgePalette(i, screen))) {
            controls.input.edit =
                RecipeEdit{ui.forgeSlot, static_cast<int>(empty - recipe.begin()), paletteRune(i)};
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
            controls.ui.slot = i;
            controls.ui.forgeSlot =
                hotItem(i).kind == Kind::Glyph ? hotItem(i).slot : controls.ui.forgeSlot;
        }
    }
    return controls;
}

static std::optional<Dir> stepDir(Tile from, Tile to) {
    for (const Dir dir : allDirs) {
        if (neighbor(from, dir) == to) {
            return dir;
        }
    }
    return std::nullopt;
}

static Controls buildAction(Controls controls, Tile tile) {
    const HotItem item = hotItem(controls.ui.slot);
    Placement placement{tile, item.kind, controls.ui.dir, item.slot};
    if (item.kind == Kind::Path && controls.drag.last && *controls.drag.last != tile) {
        if (const std::optional<Dir> dir = stepDir(*controls.drag.last, tile)) {
            controls.ui.dir = *dir;
            placement.dir = *dir;
            controls.input.place.push_back({*controls.drag.last, Kind::Path, *dir, 0});
        }
    }
    controls.input.place.push_back(placement);
    controls.drag.last = tile;
    return controls;
}

Controls gatherInput(const World& world, Ui ui, Drag drag, const Camera2D& camera, Vector2 screen) {
    Controls controls{Input{}, ui, drag};
    controls.input.move = ui.forge ? Vec{} : moveVector();
    const bool clicked = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
    if (ui.forge) {
        return clicked ? forgeClick(world, std::move(controls), screen) : controls;
    }
    if (overHud(screen)) {
        controls.drag.last.reset();
        return clicked ? hotbarClick(world, std::move(controls), screen) : controls;
    }
    const Tile tile = mouseTile(camera);
    if (IsMouseButtonDown(MOUSE_BUTTON_LEFT) && (clicked || controls.drag.last != tile)) {
        controls = buildAction(std::move(controls), tile);
    }
    if (!IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
        controls.drag.last.reset();
    }
    if (IsMouseButtonDown(MOUSE_BUTTON_RIGHT)) {
        controls.input.remove = tile;
    }
    return controls;
}

std::optional<Ghost> ghostAt(const World& world, const Ui& ui, const Camera2D& camera,
                             Vector2 screen) {
    if (ui.forge || overHud(screen) || !slotUnlocked(world, ui.slot)) {
        return std::nullopt;
    }
    const HotItem item = hotItem(ui.slot);
    const Placement placement{mouseTile(camera), item.kind, ui.dir, item.slot};
    return Ghost{placement, canPlace(world, placement)};
}

} // namespace ley
