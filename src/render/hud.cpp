#include "render/hud.hpp"

#include <algorithm>
#include <cmath>
#include <optional>

#include "render/economy_hud.hpp"
#include "render/heart.hpp"
#include "render/layout.hpp"
#include "render/palette.hpp"
#include "render/structures.hpp"

namespace ley {

static constexpr Color panelFill{11, 11, 22, 220};
static constexpr Color panelLine{42, 42, 72, 255};
static constexpr Color shadowRed{255, 59, 92, 255};
static constexpr Color dim{70, 68, 100, 255};

static void panel(Rectangle rect, float roundness) {
    DrawRectangleRounded(rect, roundness, 8, panelFill);
    DrawRectangleRoundedLinesEx(rect, roundness, 8, 1.5F, panelLine);
}

static Vector2 centerOf(Rectangle rect) {
    return {rect.x + rect.width / 2.0F, rect.y + rect.height / 2.0F};
}

bool slotUnlocked(const World& world, int index) {
    if (index < 0 || index >= hotbarSlots) {
        return false;
    }
    return world.knowledge.kinds[static_cast<int>(hotItem(index).kind)];
}

static void drawSlotIcon(const World& world, const Ui& ui, int index, Rectangle rect, float time) {
    const Vector2 center = centerOf(rect);
    const HotItem item = hotItem(index);
    const bool selected = ui.slot.has_value() && *ui.slot == index;
    if (!slotUnlocked(world, index)) {
        drawLock(center, 9.0F, dim);
        return;
    }
    if (item.kind == Kind::Glyph) {
        const Recipe& recipe = world.recipes[static_cast<std::size_t>(item.slot)];
        const std::vector<Orb> outputs = previewRecipe(recipe);
        const Color tint = outputs.empty() ? dim : elementColor(outputs.front().element);
        drawRuneCircle(recipe, center, 19.0F, selected ? time * 0.8F : 0.0F, tint);
        return;
    }
    const Color color =
        item.kind == Kind::Infuser ? elementColor(item.element) : kindColor(item.kind);
    if (selected) {
        drawGlow(center, 30.0F, fade(color, 0.25F));
        drawKindIconFacing(item.kind, center, 18.0F, mix(color, WHITE, 0.3F), ui.dir);
        return;
    }
    drawKindIcon(item.kind, center, 17.0F, fade(color, 0.75F));
}

static void drawHotbar(const World& world, const Ui& ui, Vector2 screen, float time) {
    const Rectangle first = hotbarRect(0, screen);
    const Rectangle last = hotbarRect(hotbarSlots - 1, screen);
    panel({first.x - 12, first.y - 12, last.x + last.width - first.x + 24, first.height + 24},
          0.3F);
    for (int i = 0; i < hotbarSlots; ++i) {
        const Rectangle rect = hotbarRect(i, screen);
        const bool selected = ui.slot.has_value() && *ui.slot == i;
        DrawRectangleRounded(rect, 0.25F, 6, {21, 21, 42, 255});
        DrawRectangleRoundedLinesEx(rect, 0.25F, 6, selected ? 2.5F : 1.5F,
                                    selected ? Color{180, 220, 255, 255} : panelLine);
        drawSlotIcon(world, ui, i, rect, time);
        if (slotUnlocked(world, i)) {
            drawSlotEconomy(world, hotItem(i).kind, rect);
        }
        if (selected && slotUnlocked(world, i) && hotItem(i).kind == Kind::Glyph) {
            drawArrow({rect.x + rect.width - 10, rect.y + 10}, ui.dir, 5.0F, WHITE);
        }
    }
}

static void drawKnowledge(const World& world) {
    panel({20, 20, 10 * 40.0F + 16, 2 * 40.0F + 16}, 0.2F);
    for (int i = 0; i < paletteSize; ++i) {
        const Rune rune = paletteRune(i);
        const bool known = world.knowledge.runes[static_cast<int>(rune)];
        const Vector2 center{48.0F + static_cast<float>(i) * 40.0F, 48.0F};
        drawRune(rune, center, 11.0F, known ? runeColor(rune) : fade(dim, 0.5F));
    }
    const Kind kinds[] = {Kind::Path,   Kind::Well,   Kind::Glyph,  Kind::Tower,
                          Kind::Beacon, Kind::Grower, Kind::Portal, Kind::Wall};
    for (int i = 0; i < legacyKindCount; ++i) {
        const bool known = world.knowledge.kinds[static_cast<int>(kinds[i])];
        drawKindIcon(kinds[i], {48.0F + static_cast<float>(i) * 40.0F, 88.0F}, 12.0F,
                     known ? kindColor(kinds[i]) : fade(dim, 0.5F));
    }
}

static void drawPulseRing(const World& world, Vector2 screen, float time) {
    const Vector2 center{screen.x - 64.0F, 64.0F};
    const float remaining = static_cast<float>(ticksToPulse(world));
    const float period = static_cast<float>(
        world.tick < firstPulseOf(world) ? firstPulseOf(world) : pulsePeriodOf(world));
    const float progress = 1.0F - remaining / period;
    const bool imminent = remaining < 10.0F * ticksPerSecond;
    DrawCircleV(center, 44.0F, panelFill);
    DrawRing(center, 30.0F, 36.0F, 0, 360, 48, {30, 29, 58, 255});
    const float flash = imminent ? 0.6F + 0.4F * std::sin(time * 10.0F) : 1.0F;
    DrawRing(center, 30.0F, 36.0F, -90.0F, -90.0F + 360.0F * progress, 48, fade(shadowRed, flash));
    DrawCircleV(center, 14.0F, {201, 196, 255, 255});
    DrawCircleV({center.x + 6.0F, center.y - 4.0F}, 12.0F, panelFill);
    for (int i = 0; i < std::min(world.wave, 12); ++i) {
        DrawCircleV({center.x - 33.0F + static_cast<float>(i % 6) * 13.0F,
                     center.y + 58.0F + static_cast<float>(i / 6) * 12.0F},
                    4.0F, shadowRed);
    }
}

static Color minimapLeyline(const LeyCell& cell) {
    const Color color = elementColor(cell.element);
    if (cell.partner != Element::Raw) {
        return mix(mix(color, elementColor(cell.partner), 0.5F), WHITE, 0.4F);
    }
    return mix(color, BLACK, 0.35F);
}

static Color minimapColor(const World& world, const TerrainCache& cache,
                          const std::vector<LightSource>& sources, Tile tile) {
    if (world.structures.contains(tile)) {
        return {200, 220, 255, 255};
    }
    switch (cachedTerrain(cache, world, tile)) {
    case Terrain::Void:
        return {6, 6, 14, 255};
    case Terrain::Leyline:
        return minimapLeyline(cachedLeyline(cache, world, tile));
    default:
        return mix({22, 20, 42, 255}, {70, 62, 130, 255}, lightFrom(sources, tileCenter(tile)));
    }
}

static void drawMinimap(const World& world, const TerrainCache& cache, Vector2 screen) {
    constexpr int radius = 24;
    constexpr int stride = 2;
    constexpr float cell = 3.0F;
    const float size = (radius * 2 + 1) * cell;
    const Rectangle frame{screen.x - size - 32.0F, screen.y - size - 32.0F, size + 16, size + 16};
    panel(frame, 0.12F);
    const Tile origin = tileAt(world.player);
    const std::vector<LightSource> sources = lightSources(world);
    for (int row = -radius; row <= radius; ++row) {
        for (int col = -radius; col <= radius; ++col) {
            const Color color = minimapColor(
                world, cache, sources, {origin.col + col * stride, origin.row + row * stride});
            DrawRectangleRec({frame.x + 8 + static_cast<float>(col + radius) * cell,
                              frame.y + 8 + static_cast<float>(row + radius) * cell, cell, cell},
                             color);
        }
    }
    const Vector2 middle{frame.x + 8 + (radius + 0.5F) * cell,
                         frame.y + 8 + (radius + 0.5F) * cell};
    const auto marker = [&](Vec pos) -> std::optional<Vector2> {
        const float offsetX = (pos.px - world.player.px) * cell / stride;
        const float offsetY = (pos.py - world.player.py) * cell / stride;
        if (std::abs(offsetX) >= radius * cell || std::abs(offsetY) >= radius * cell) {
            return std::nullopt;
        }
        return Vector2{middle.x + offsetX, middle.y + offsetY};
    };
    for (const Creature& creature : world.creatures) {
        if (const std::optional<Vector2> spot = marker(creature.pos)) {
            DrawCircleV(*spot, 2.0F, shadowRed);
        }
    }
    if (const std::optional<Vector2> spot = marker(tileCenter(world.heartHome))) {
        drawGlow(*spot, 9.0F, fade(heartGold, 0.6F));
        DrawCircleV(*spot, 3.0F, heartGold);
    }
    DrawCircleV(middle, 3.0F, WHITE);
}

void drawHud(const World& world, const TerrainCache& cache, const Ui& ui, Vector2 screen,
             float time) {
    drawKnowledge(world);
    drawPulseRing(world, screen, time);
    drawHotbar(world, ui, screen, time);
    drawMinimap(world, cache, screen);
}

} // namespace ley
