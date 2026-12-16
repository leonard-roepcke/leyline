#include <cmath>

#include "render/palette.hpp"
#include "render/scene.hpp"
#include "render/shapes.hpp"
#include "render/structures.hpp"

namespace ley {

static constexpr Color railColor{74, 70, 140, 255};
static constexpr Color bedColor{30, 29, 62, 255};
static constexpr Color chevronColor{150, 200, 255, 255};
static constexpr float beltSpeed = 1.2F;

static bool pathPointsInto(const World& world, Tile tile, Dir side) {
    const Structure* other = structureAt(world, neighbor(tile, side));
    return other != nullptr && other->kind == Kind::Path && other->dir == opposite(side);
}

static bool sourceAt(const World& world, Tile tile, Dir side) {
    const Structure* other = structureAt(world, neighbor(tile, side));
    return other != nullptr && (other->kind == Kind::Well || other->kind == Kind::Glyph);
}

Dir beltEntry(const World& world, Tile tile, const Structure& path) {
    const Dir back = opposite(path.dir);
    if (pathPointsInto(world, tile, back) || sourceAt(world, tile, back)) {
        return back;
    }
    for (const Dir side : {rotateCw(path.dir), opposite(rotateCw(path.dir))}) {
        if (pathPointsInto(world, tile, side)) {
            return side;
        }
    }
    return back;
}

static Vector2 edgePoint(Vector2 center, Dir dir) {
    return {center.x + static_cast<float>(dirCol(dir)) * tilePx / 2.0F,
            center.y + static_cast<float>(dirRow(dir)) * tilePx / 2.0F};
}

static Vector2 lerpPoint(Vector2 from, Vector2 to, float amount) {
    return {from.x + (to.x - from.x) * amount, from.y + (to.y - from.y) * amount};
}

static void drawBed(Vector2 entry, Vector2 center, Vector2 exit) {
    DrawLineEx(entry, center, 16.0F, railColor);
    DrawLineEx(center, exit, 16.0F, railColor);
    DrawCircleV(center, 8.0F, railColor);
    DrawLineEx(entry, center, 11.0F, bedColor);
    DrawLineEx(center, exit, 11.0F, bedColor);
    DrawCircleV(center, 5.5F, bedColor);
}

void drawBelt(const World& world, Tile tile, const Structure& path, float time) {
    const Vector2 center = toPx(tileCenter(tile));
    const Dir entry = beltEntry(world, tile, path);
    const Vector2 entryPoint = edgePoint(center, entry);
    const Vector2 exitPoint = edgePoint(center, path.dir);
    drawBed(entryPoint, center, exitPoint);
    const float inAngle = dirAngle(opposite(entry));
    const float outAngle = dirAngle(path.dir);
    for (int i = 0; i < 2; ++i) {
        const float phase = time * beltSpeed + static_cast<float>(i) * 0.5F;
        const float along = phase - std::floor(phase);
        const bool first = along < 0.5F;
        const Vector2 point = first ? lerpPoint(entryPoint, center, along * 2.0F)
                                    : lerpPoint(center, exitPoint, along * 2.0F - 1.0F);
        const float angle = first ? inAngle : outAngle;
        drawChevron(polar(point, angle, 3.0F), angle, 4.5F, 2.0F, fade(chevronColor, 0.75F));
    }
}

} // namespace ley
