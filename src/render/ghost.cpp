#include "render/ghost.hpp"

#include <cmath>

#include "render/heart.hpp"
#include "render/palette.hpp"
#include "render/shapes.hpp"
#include "render/structures.hpp"

namespace ley {

static constexpr Color validColor{140, 255, 200, 255};
static constexpr Color invalidColor{255, 59, 92, 255};

static void drawFlowLine(Vector2 center, float facing, float tiles, float time, Color color) {
    const Vector2 end = polar(center, facing, tiles * tilePx);
    DrawLineEx(polar(center, facing, 16.0F), end, 1.5F, fade(color, 0.4F));
    for (int i = 0; i < 4; ++i) {
        const float shifted = time * 0.8F + static_cast<float>(i) / 4.0F;
        const float phase = shifted - std::floor(shifted);
        drawChevron(polar(center, facing, 18.0F + phase * (tiles * tilePx - 18.0F)), facing, 6.0F,
                    2.0F, fade(color, 0.8F * (1.0F - phase)));
    }
}

static void drawTowerArea(Vector2 center, float time, Color color) {
    const float reach = towerStats(Element::Raw).range * tilePx;
    DrawCircleV(center, reach, fade(color, 0.06F));
    drawDashedRing(center, reach, 2.0F, 36, time * 0.25F, fade(color, 0.7F));
}

static void drawBeaconArea(Vector2 center, float time, Color color) {
    const float base = beaconRadius(0.0F) * tilePx;
    const float full = beaconRadius(1.0e6F) * tilePx;
    DrawCircleV(center, base, fade(color, 0.08F));
    DrawRing(center, base - 1.0F, base + 1.0F, 0, 360, 48, fade(color, 0.6F));
    drawDashedRing(center, full, 1.5F, 48, -time * 0.15F, fade(color, 0.3F));
}

static void drawGrowerArea(Vector2 center, Dir dir, float time, Color color) {
    const float half = (static_cast<float>(growReach) + 0.5F) * tilePx;
    DrawRectangleLinesEx({center.x - half, center.y - half, half * 2.0F, half * 2.0F}, 1.5F,
                         fade(color, 0.3F));
    drawFlowLine(center, dirAngle(dir), static_cast<float>(growReach), time, color);
}

static void drawArea(const Placement& placement, Vector2 center, float time, Color color) {
    switch (placement.kind) {
    case Kind::Tower:
        drawTowerArea(center, time, color);
        break;
    case Kind::Beacon:
        drawBeaconArea(center, time, color);
        break;
    case Kind::Grower:
        drawGrowerArea(center, placement.dir, time, color);
        break;
    case Kind::Portal:
        drawFlowLine(center, dirAngle(placement.dir), 10.0F, time, color);
        break;
    case Kind::Path:
        drawFlowLine(center, dirAngle(placement.dir), 1.5F, time, color);
        break;
    default:
        break;
    }
}

static void drawCross(Vector2 center) {
    const float arm = tilePx * 0.42F;
    DrawLineEx({center.x - arm, center.y - arm}, {center.x + arm, center.y + arm}, 3.0F,
               invalidColor);
    DrawLineEx({center.x - arm, center.y + arm}, {center.x + arm, center.y - arm}, 3.0F,
               invalidColor);
}

static void drawPoverty(Vector2 spot, float time) {
    const float pulse = 0.6F + 0.4F * std::sin(time * 6.0F);
    DrawCircleV(spot, 9.0F, Color{12, 11, 24, 230});
    drawEssenceCrystal(spot, 6.5F, fade(heartGold, 0.5F));
    DrawLineEx({spot.x - 7.0F, spot.y + 7.0F}, {spot.x + 7.0F, spot.y - 7.0F}, 2.2F,
               fade(invalidColor, pulse));
}

void drawGhost(const World& world, const Ghost& ghost, float time) {
    const Placement& placement = ghost.placement;
    const Vector2 center = toPx(tileCenter(placement.tile));
    const Color color = ghost.valid ? kindColor(placement.kind) : invalidColor;
    drawArea(placement, center, time, ghost.valid ? color : fade(invalidColor, 0.5F));
    const float pulse = 0.6F + 0.4F * std::sin(time * 5.0F);
    DrawRectangleLinesEx({center.x - tilePx / 2, center.y - tilePx / 2, tilePx, tilePx}, 2.0F,
                         fade(ghost.valid ? validColor : invalidColor, pulse));
    if (placement.kind == Kind::Glyph) {
        const Recipe& recipe = world.recipes[static_cast<std::size_t>(placement.slot)];
        const std::vector<Orb> outputs = previewRecipe(recipe);
        const Element tint = outputs.empty() ? Element::Raw : outputs.front().element;
        drawRuneCircle(recipe, center, 11.0F, time * 0.35F,
                       ghost.valid ? elementColor(tint) : invalidColor);
    } else {
        drawKindIconFacing(placement.kind, center, 12.0F, fade(color, 0.85F), placement.dir);
    }
    if (!ghost.valid) {
        drawCross(center);
    }
    if (!ghost.affordable) {
        drawPoverty({center.x + tilePx * 0.55F, center.y - tilePx * 0.55F}, time);
    }
}

} // namespace ley
