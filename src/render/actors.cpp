#include "render/actors.hpp"

#include <cmath>

#include "render/palette.hpp"
#include "render/shapes.hpp"

namespace ley {

static constexpr Color shadowRed{255, 59, 92, 255};
static constexpr Color crimson{150, 16, 48, 255};
static constexpr Color shadowBody{7, 3, 10, 255};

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
        drawOrb(moving.orb, center, 1.0F);
    }
}

static void drawEyes(Vector2 center, float size) {
    for (const float side : {-1.0F, 1.0F}) {
        const Vector2 outer{center.x + side * size * 0.5F, center.y - size * 0.28F};
        const Vector2 inner{center.x + side * size * 0.1F, center.y - size * 0.02F};
        const Vector2 lower{center.x + side * size * 0.36F, center.y + size * 0.14F};
        drawGlow({(outer.x + inner.x) / 2.0F, center.y - size * 0.05F}, size * 0.5F,
                 fade(shadowRed, 0.6F));
        drawTriangleAny(outer, inner, lower, shadowRed);
    }
}

static void drawCreature(const Creature& creature, int index, float time) {
    const Vector2 center = toPx(creature.pos);
    const float size = 9.0F + 6.0F * std::sqrt(creature.maxHp / 20.0F);
    const float seed = static_cast<float>(index) * 1.7F;
    DrawCircleGradient(static_cast<int>(center.x), static_cast<int>(center.y), size * 2.8F,
                       fade(BLACK, 0.6F), fade(BLACK, 0.0F));
    drawGlow(center, size * 2.0F, fade(crimson, 0.4F + 0.15F * std::sin(time * 4.0F + seed)));
    constexpr int spikes = 9;
    for (int i = 0; i < spikes; ++i) {
        const float angle = static_cast<float>(i) * tau / spikes + time * 0.5F + seed;
        const float reach =
            size * (1.05F + 0.3F * std::sin(time * 7.0F + seed + static_cast<float>(i) * 1.3F));
        drawSpike(center, angle, reach + 2.0F, size * 0.6F, crimson);
        drawSpike(center, angle, reach, size * 0.5F, shadowBody);
    }
    DrawCircleV(center, size * 0.68F, shadowBody);
    drawEyes(center, size);
    const float ratio = creature.hp / creature.maxHp;
    DrawRing(center, size * 0.75F, size * 0.85F, -90.0F, -90.0F + 360.0F * ratio, 24,
             fade(shadowRed, 0.45F));
}

void drawCreatures(const World& world, float time) {
    int index = 0;
    for (const Creature& creature : world.creatures) {
        drawCreature(creature, index, time);
        ++index;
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
