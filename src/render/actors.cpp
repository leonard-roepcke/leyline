#include "render/actors.hpp"

#include <cmath>

#include "render/palette.hpp"
#include "render/shapes.hpp"

namespace ley {

static bool contains(const TileRange& range, Tile tile) {
    return tile.col >= range.minCol && tile.col <= range.maxCol && tile.row >= range.minRow &&
           tile.row <= range.maxRow;
}

void drawOrbs(const World& world, const TileRange& range) {
    for (const MovingOrb& moving : world.orbs) {
        if (!contains(range, moving.tile)) {
            continue;
        }
        const Structure* path = structureAt(world, moving.tile);
        const Dir dir = path == nullptr ? Dir::East : path->dir;
        const float shift = (std::min(moving.progress, 1.0F) - 0.5F) * tilePx;
        const Vector2 center = polar(toPx(tileCenter(moving.tile)), dirAngle(dir), shift);
        const Color color = elementColor(moving.orb.element);
        DrawLineEx(polar(center, dirAngle(dir), -9.0F), center, 3.0F, fade(color, 0.35F));
        if (moving.orb.element == world.demand.element) {
            drawGlow(center, 15.0F, fade(mix(color, WHITE, 0.3F), 0.6F));
            DrawRing(center, 7.0F, 8.2F, 0, 360, 20, fade(mix(color, WHITE, 0.5F), 0.8F));
        }
        drawOrb(moving.orb, center, 1.0F);
    }
}

static Vector2 jag(Vector2 from, Vector2 to, float fraction, float offset) {
    const float dx = to.x - from.x;
    const float dy = to.y - from.y;
    const float length = std::max(1.0F, std::sqrt(dx * dx + dy * dy));
    return {from.x + dx * fraction - dy / length * offset,
            from.y + dy * fraction + dx / length * offset};
}

void drawBeams(const World& world) {
    for (const Beam& beam : world.beams) {
        const float alpha = static_cast<float>(beam.ttl) / 12.0F;
        const Color color = elementColor(beam.element);
        const Vector2 from = toPx(beam.from);
        const Vector2 to = toPx(beam.to);
        Vector2 previous = from;
        for (int i = 1; i <= 4; ++i) {
            const float wiggle =
                i == 4 ? 0.0F : std::sin(static_cast<float>(beam.ttl * 7 + i * 3)) * 5.0F;
            const Vector2 next = jag(from, to, static_cast<float>(i) / 4.0F, wiggle);
            DrawLineEx(previous, next, 7.0F, fade(color, alpha * 0.3F));
            DrawLineEx(previous, next, 2.2F, fade(mix(color, WHITE, 0.4F), alpha));
            previous = next;
        }
        drawGlow(to, 16.0F, fade(color, alpha * 0.8F));
        drawStar(to, 4, 10.0F * alpha, 2.0F, static_cast<float>(beam.ttl), fade(WHITE, alpha));
    }
}

} // namespace ley
