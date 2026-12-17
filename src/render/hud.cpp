#include "render/hud.hpp"

#include <algorithm>
#include <cmath>
#include <optional>

#include "render/economy_hud.hpp"
#include "render/heart.hpp"
#include "render/layout.hpp"
#include "render/machines.hpp"
#include "render/palette.hpp"
#include "render/shapes.hpp"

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
    const Color color = itemColor(item.kind, item.element);
    if (selected) {
        const float pulse = 0.5F + 0.5F * std::sin(time * 3.0F);
        drawGlow(center, 30.0F, fade(color, 0.2F + pulse * 0.1F));
        drawItemIcon(item.kind, item.element, center, 16.0F, mix(color, WHITE, 0.3F), ui.dir);
        return;
    }
    drawItemIcon(item.kind, item.element, center, 15.0F, fade(color, 0.75F), Dir::North);
}

void drawKeyCap(KeyCap key, Vector2 center, float height, Color color) {
    const float digitHeight = height * 0.56F;
    const float width = height * (key.shift ? 1.45F : 1.0F);
    const Rectangle cap{center.x - width / 2.0F, center.y - height / 2.0F, width, height};
    DrawRectangleRounded(cap, 0.3F, 6, Color{8, 8, 18, 230});
    DrawRectangleRoundedLinesEx(cap, 0.3F, 6, std::max(1.0F, height * 0.07F), fade(color, 0.7F));
    const float digitWidth = digitHeight * 0.5F;
    float left = center.x - digitWidth / 2.0F;
    if (key.shift) {
        const Vector2 arrow{cap.x + height * 0.36F, center.y};
        const float size = height * 0.2F;
        drawTriangleAny({arrow.x, arrow.y - size * 1.4F}, {arrow.x - size * 1.1F, arrow.y},
                        {arrow.x + size * 1.1F, arrow.y}, color);
        DrawRectangleRec({arrow.x - size * 0.45F, arrow.y, size * 0.9F, size * 1.2F}, color);
        left = cap.x + width - height * 0.36F - digitWidth / 2.0F;
    }
    drawDigits(key.digit, {left, center.y - digitHeight / 2.0F}, digitHeight, color);
}

static void drawSlotKey(int index, Rectangle rect, bool bright) {
    const KeyCap key = slotKey(index);
    if (!key.bound) {
        return;
    }
    const float width = key.shift ? 20.0F : 14.0F;
    drawKeyCap(key, {rect.x + 4.0F + width / 2.0F, rect.y + 11.0F}, 14.0F,
               bright ? WHITE : fade(Color{170, 170, 210, 255}, 0.55F));
}

static void drawSlotTooltip(const World& world, int index, Vector2 screen) {
    const Rectangle rect = hotbarRect(index, screen);
    const HotItem item = hotItem(index);
    const KeyCap key = slotKey(index);
    const int cost = costOf(item.kind);
    const float costWidth = digitsWidth(static_cast<int>(digitsOf(cost).size()), 20.0F);
    const float keyWidth = key.bound ? (key.shift ? 46.0F : 32.0F) + 14.0F : 0.0F;
    const float width = 24.0F + keyWidth + 22.0F + costWidth + 16.0F;
    const Rectangle tip{rect.x + rect.width / 2.0F - width / 2.0F, rect.y - 58.0F, width, 44.0F};
    const Color tint = itemColor(item.kind, item.element);
    DrawRectangleRounded(tip, 0.35F, 8, panelFill);
    DrawRectangleRoundedLinesEx(tip, 0.35F, 8, 1.5F, fade(tint, 0.8F));
    float cursor = tip.x + 16.0F;
    if (key.bound) {
        const float capWidth = key.shift ? 46.0F : 32.0F;
        drawKeyCap(key, {cursor + capWidth / 2.0F, tip.y + tip.height / 2.0F}, 32.0F, WHITE);
        cursor += capWidth + 14.0F;
    }
    const bool affordable = canAfford(world, item.kind);
    const Color price = affordable ? heartGold : shadowRed;
    drawEssenceCrystal({cursor + 8.0F, tip.y + tip.height / 2.0F}, 9.0F, price);
    drawDigits(cost, {cursor + 24.0F, tip.y + 12.0F}, 20.0F, price);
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
            drawSlotKey(i, rect, selected);
        }
    }
}

static std::optional<int> hoveredSlot(Vector2 screen, Vector2 mouse) {
    for (int i = 0; i < hotbarSlots; ++i) {
        if (CheckCollisionPointRec(mouse, hotbarRect(i, screen))) {
            return i;
        }
    }
    return std::nullopt;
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
    const Color color = tierColor(cell.tier);
    return cell.tier == LeylineTier::Blue ? mix(color, BLACK, 0.3F) : mix(color, WHITE, 0.15F);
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
             float time, Vector2 mouse) {
    drawPulseRing(world, screen, time);
    drawHotbar(world, ui, screen, time);
    drawMinimap(world, cache, screen);
    const std::optional<int> hovered = hoveredSlot(screen, mouse);
    if (hovered && slotUnlocked(world, *hovered)) {
        drawSlotTooltip(world, *hovered, screen);
    }
}

} // namespace ley
