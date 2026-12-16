#include <algorithm>
#include <cmath>

#include "render/actors.hpp"
#include "render/palette.hpp"
#include "render/shapes.hpp"

namespace ley {

static constexpr Color shadowRed{255, 59, 92, 255};
static constexpr Color crimson{150, 16, 48, 255};
static constexpr Color shadowBody{7, 3, 10, 255};
static constexpr Color armor{30, 10, 22, 255};

static void drawEyes(Vector2 center, float size, float slant, Color color) {
    for (const float side : {-1.0F, 1.0F}) {
        const Vector2 outer{center.x + side * size * 0.5F, center.y - size * (0.28F + slant)};
        const Vector2 inner{center.x + side * size * 0.1F, center.y - size * 0.02F};
        const Vector2 lower{center.x + side * size * 0.36F, center.y + size * 0.14F};
        drawGlow({(outer.x + inner.x) / 2.0F, center.y - size * 0.05F}, size * 0.5F,
                 fade(color, 0.6F));
        drawTriangleAny(outer, inner, lower, color);
    }
}

static void drawUmbra(Vector2 center, float size) {
    DrawCircleGradient(static_cast<int>(center.x), static_cast<int>(center.y), size * 2.8F,
                       fade(BLACK, 0.6F), fade(BLACK, 0.0F));
}

static void drawShade(Vector2 center, float size, float seed, float time) {
    drawUmbra(center, size);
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
    drawEyes(center, size, 0.0F, shadowRed);
}

static void drawHorn(Vector2 base, float side, float size, Color color) {
    Vector2 previous = base;
    for (int i = 1; i <= 4; ++i) {
        const float fraction = static_cast<float>(i) / 4.0F;
        const float angle = -tau / 4.0F + side * (1.0F - fraction * 1.3F);
        const Vector2 next = polar(previous, angle, size * 0.34F);
        DrawLineEx(previous, next, size * 0.36F * (1.1F - fraction * 0.85F), color);
        DrawCircleV(next, size * 0.18F * (1.1F - fraction * 0.85F), color);
        previous = next;
    }
}

static void drawBrute(Vector2 center, float size, float seed, float time) {
    const float breath = 1.0F + 0.04F * std::sin(time * 2.0F + seed);
    drawUmbra(center, size * 1.2F);
    drawGlow(center, size * 2.2F, fade(crimson, 0.45F + 0.1F * std::sin(time * 2.0F + seed)));
    for (const float side : {-1.0F, 1.0F}) {
        const Vector2 root{center.x + side * size * 0.42F, center.y - size * 0.5F};
        drawHorn(root, side, size * 1.12F, mix(crimson, shadowRed, 0.4F));
        drawHorn(root, side, size, shadowBody);
    }
    constexpr int plates = 7;
    for (int i = 0; i < plates; ++i) {
        const float angle = static_cast<float>(i) * tau / plates + tau / 4.0F + seed * 0.1F;
        const Vector2 spot = polar(center, angle, size * 0.78F * breath);
        drawKite(spot, angle, size * 0.42F, size * 0.2F, size * 0.62F, crimson);
        drawKite(spot, angle, size * 0.34F, size * 0.14F, size * 0.48F, armor);
    }
    DrawCircleV(center, size * 0.8F * breath, shadowBody);
    DrawRing(center, size * 0.62F, size * 0.7F, 200, 340, 16, fade(crimson, 0.8F));
    drawEyes({center.x, center.y + size * 0.05F}, size * 0.8F, 0.12F, shadowRed);
    DrawLineEx({center.x - size * 0.22F, center.y + size * 0.38F},
               {center.x + size * 0.22F, center.y + size * 0.38F}, size * 0.08F,
               fade(shadowRed, 0.7F));
}

static void drawSmoke(Vector2 center, float size, float seed, float time) {
    constexpr int puffs = 7;
    for (int i = 0; i < puffs; ++i) {
        const float shifted = time * 1.6F + static_cast<float>(i) / puffs + seed;
        const float phase = shifted - std::floor(shifted);
        const float sway = std::sin(time * 3.0F + phase * 6.0F + seed) * size * 0.6F;
        const Vector2 puff{center.x + sway * phase, center.y + size * (0.6F + phase * 2.6F)};
        DrawCircleV(puff, size * (0.45F + phase * 0.6F),
                    fade({110, 36, 70, 255}, 0.55F * (1 - phase)));
        DrawCircleV({puff.x, puff.y - size * 0.3F}, size * 0.12F,
                    fade(shadowRed, 0.9F * (1 - phase)));
    }
}

static void drawWisp(Vector2 center, float size, float seed, float time) {
    const float flicker =
        0.55F + 0.45F * std::abs(std::sin(time * 19.0F + seed) * std::sin(time * 7.0F + seed));
    const Vector2 body{center.x + std::sin(time * 11.0F + seed) * size * 0.15F, center.y};
    drawSmoke(body, size, seed, time);
    drawGlow(body, size * 2.6F, fade(shadowRed, 0.35F * flicker));
    drawKite(body, -tau / 4.0F, size * 1.5F, size * 0.8F, size * 1.3F, fade(crimson, flicker));
    drawKite(body, -tau / 4.0F, size * 1.3F, size * 0.65F, size * 1.05F, shadowBody);
    DrawCircleV(body, size * 0.55F, shadowBody);
    drawEyes(body, size * 0.85F, 0.05F, mix(shadowRed, WHITE, 0.35F * flicker));
}

void drawShadow(CreatureKind kind, Vector2 center, float size, float seed, float time) {
    switch (kind) {
    case CreatureKind::Brute:
        drawBrute(center, size, seed, time);
        break;
    case CreatureKind::Wisp:
        drawWisp(center, size, seed, time);
        break;
    default:
        drawShade(center, size, seed, time);
        break;
    }
}

static float creatureSize(CreatureKind kind) {
    switch (kind) {
    case CreatureKind::Brute:
        return 20.0F;
    case CreatureKind::Wisp:
        return 9.0F;
    default:
        return 13.0F;
    }
}

void drawCreatures(const World& world, float time) {
    int index = 0;
    for (const Creature& creature : world.creatures) {
        const Vector2 center = toPx(creature.pos);
        const float size = creatureSize(creature.kind);
        drawShadow(creature.kind, center, size, static_cast<float>(index) * 1.7F, time);
        const float ratio = std::clamp(creature.hp / creature.maxHp, 0.0F, 1.0F);
        DrawRing(center, size * 0.75F, size * 0.85F, -90.0F, -90.0F + 360.0F * ratio, 24,
                 fade(shadowRed, 0.45F));
        ++index;
    }
}

} // namespace ley
