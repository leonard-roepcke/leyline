#include "render/heart.hpp"

#include <algorithm>
#include <cmath>
#include <vector>

#include "core/random.hpp"
#include "render/overlay.hpp"
#include "render/palette.hpp"
#include "render/shapes.hpp"

namespace ley {

static constexpr Color facetDark{96, 38, 12, 255};
static constexpr Color facetGold{226, 140, 38, 255};
static constexpr Color crackColor{46, 20, 8, 235};
static constexpr float heartSize = 34.0F;

static float hpRatio(const Structure& heart) {
    return std::clamp(heart.hp / structureMaxHp(Kind::Heart), 0.0F, 1.0F);
}

static Vector2 bodyCenter(Vector2 center, float size) {
    return {center.x, center.y - size * 0.32F};
}

static void drawOrbit(Vector2 center, float radius, float tilt, bool front, Color color) {
    constexpr int segments = 36;
    const auto point = [&](int index) {
        const float angle = static_cast<float>(index) * tau / segments;
        const float across = std::cos(angle) * radius;
        const float down = std::sin(angle) * radius * 0.34F;
        return Vector2{center.x + across * std::cos(tilt) - down * std::sin(tilt),
                       center.y + across * std::sin(tilt) + down * std::cos(tilt)};
    };
    for (int i = 0; i < segments; ++i) {
        const bool isFront = std::sin(static_cast<float>(i) * tau / segments) > 0.0F;
        if (isFront == front) {
            DrawLineEx(point(i), point(i + 1), 1.8F, color);
        }
    }
}

static Vector2 orbitPoint(Vector2 center, float radius, float tilt, float angle) {
    const float across = std::cos(angle) * radius;
    const float down = std::sin(angle) * radius * 0.34F;
    return {center.x + across * std::cos(tilt) - down * std::sin(tilt),
            center.y + across * std::sin(tilt) + down * std::cos(tilt)};
}

static void drawOrbits(const World& world, Vector2 center, float time, bool front) {
    const int rings = orbitRings(world.heartLevel);
    for (int i = 0; i < rings; ++i) {
        const auto index = static_cast<float>(i);
        const float radius = 36.0F + index * 6.0F;
        const float tilt = -0.5F + index * tau / static_cast<float>(rings * 2) + time * 0.04F;
        drawOrbit(center, radius, tilt, front, fade(heartGold, front ? 0.75F : 0.3F));
        const float angle = time * (1.3F - index * 0.12F) + index * 2.1F;
        if ((std::sin(angle) > 0.0F) == front) {
            const Vector2 bead = orbitPoint(center, radius, tilt, angle);
            DrawCircleV(bead, 3.2F, fade(heartGold, 0.5F));
            DrawCircleV(bead, 2.0F, heartWhite);
        }
    }
}

static Color facetColor(int index, int count, Color tint, float tintAmount) {
    const float angle = static_cast<float>(index) * tau / static_cast<float>(count);
    const float facet = (index / 4) % 2 == 0 ? 0.0F : 0.3F;
    const float light = std::clamp(0.2F + 0.35F * std::cos(angle + 0.9F) + facet, 0.0F, 1.0F);
    const Color base = light < 0.75F ? mix(facetDark, facetGold, light / 0.75F)
                                     : mix(facetGold, heartGold, (light - 0.75F) / 0.25F * 0.6F);
    return mix(base, tint, tintAmount);
}

static void drawCracks(const std::vector<Vector2>& outline, Vector2 core, float ratio, Tile tile) {
    const int count = static_cast<int>(std::ceil((1.0F - ratio) * 7.0F));
    for (int i = 0; i < count; ++i) {
        const auto pick = static_cast<std::size_t>(unitHash(13, tile.col, tile.row, i) * 47.0F);
        Vector2 previous = outline[pick % outline.size()];
        for (int step = 1; step <= 3; ++step) {
            const float amount = static_cast<float>(step) * 0.2F;
            const float jitter = (unitHash(13, tile.col, i, step) - 0.5F) * 7.0F;
            const Vector2 next{previous.x + (core.x - previous.x) * amount + jitter,
                               previous.y + (core.y - previous.y) * amount - jitter * 0.5F};
            DrawLineEx(previous, next, 1.7F, crackColor);
            previous = next;
        }
    }
}

struct HeartLook {
    Vector2 center;
    float size;
    Color tint;
    float tintAmount;
    float alpha;
};

static void drawBody(const HeartLook& look, float ratio, Tile tile) {
    const std::vector<Vector2> outline = heartOutline(look.center, look.size);
    const Vector2 core{look.center.x, look.center.y + look.size * 0.3F};
    const int count = static_cast<int>(outline.size());
    for (int i = 0; i < count; ++i) {
        const Color color = facetColor(i, count, look.tint, look.tintAmount);
        drawTriangleAny(core, outline[static_cast<std::size_t>(i)],
                        outline[static_cast<std::size_t>((i + 1) % count)],
                        fade(color, look.alpha));
    }
    for (int i = 0; i < count; ++i) {
        DrawLineEx(outline[static_cast<std::size_t>(i)],
                   outline[static_cast<std::size_t>((i + 1) % count)], 1.6F,
                   fade(mix(facetGold, heartWhite, 0.5F), look.alpha));
    }
    drawStar(core, 4, look.size * 0.36F, look.size * 0.1F, 0.0F,
             fade(heartWhite, 0.8F * look.alpha));
    DrawCircleV(core, look.size * 0.09F, fade(WHITE, look.alpha));
    drawCracks(outline, core, ratio, tile);
}

static void drawQueue(const World& world, const Structure& heart, Vector2 center, float time) {
    const auto count = static_cast<float>(heart.inputs.size());
    for (std::size_t i = 0; i < heart.inputs.size(); ++i) {
        const Orb& orb = heart.inputs[i];
        const float angle = static_cast<float>(i) * tau / count + time * 0.9F;
        const Vector2 spot = polar(center, angle, 42.0F + std::sin(time * 2.0F + angle) * 2.0F);
        if (orb.element == world.demand.element) {
            drawGlow(spot, 12.0F, fade(elementColor(orb.element), 0.55F));
        }
        drawOrb(orb, spot, 0.55F);
    }
}

static void drawSwallow(const Structure& heart, int level, Vector2 core) {
    const float progress = digestProgress(heart.timer, level);
    if (heart.timer <= 0 || progress >= 1.0F) {
        return;
    }
    const Color color = elementColor(heart.tint);
    constexpr float sink = 0.35F;
    if (progress < sink) {
        const float amount = progress / sink;
        const Vector2 spot =
            polar(core, -tau / 4.0F + amount * tau * 1.25F, 26.0F * (1.0F - amount));
        drawOrb({heart.tint, 4}, spot, 0.9F - amount * 0.5F);
        return;
    }
    const float flash = (progress - sink) / (1.0F - sink);
    const float radius = 6.0F + flash * 34.0F;
    drawGlow(core, 30.0F * (1.0F - flash) + 10.0F, fade(color, 0.3F * (1.0F - flash)));
    DrawRing(core, radius - 2.0F * (1.0F - flash), radius, 0, 360, 40, fade(color, 1.0F - flash));
}

static void drawDemandAbove(const World& world, Vector2 body, float time) {
    const Vector2 badge{body.x, body.y - 50.0F + std::sin(time * 1.6F) * 2.0F};
    drawChevron({badge.x, badge.y + 21.0F}, tau / 4.0F, 4.0F, 1.6F,
                fade(elementColor(world.demand.element), 0.6F));
    drawDemandBadge(world.demand, badge, 13.0F, time);
}

void drawHeartAura(const World& world, float time) {
    const std::optional<Tile> tile = heartTile(world);
    if (!tile) {
        return;
    }
    const Vector2 center = toPx(tileCenter(*tile));
    const float reach = heartRadius(world.heartLevel) * tilePx;
    const float beat = heartbeat(time);
    drawGlow(center, reach, fade(facetGold, 0.14F + beat * 0.05F));
    DrawRing(center, reach * 0.55F - 1.0F, reach * 0.55F + 1.0F, 0, 360, 72,
             fade(facetGold, 0.06F + beat * 0.08F));
}

void drawHeart(const World& world, Tile tile, const Structure& heart, float time) {
    const Vector2 center = toPx(tileCenter(tile));
    const float ratio = hpRatio(heart);
    const float beat = heartbeat(time);
    const float size = heartSize * (1.0F + beat * 0.08F);
    const Vector2 body = bodyCenter(center, size);
    const float progress = heart.timer > 0 ? digestProgress(heart.timer, world.heartLevel) : 1.0F;
    const float flicker =
        ratio < 0.35F ? 0.7F + 0.3F * std::sin(time * 23.0F) * std::sin(time * 7.0F) : 1.0F;
    drawGlow(center, 70.0F + beat * 18.0F, fade(facetGold, (0.1F + beat * 0.14F) * flicker));
    drawOrbits(world, center, time, false);
    drawQueue(world, heart, center, time);
    const HeartLook look{body, size, elementColor(heart.tint), 0.3F * (1.0F - progress), flicker};
    drawBody(look, ratio, tile);
    drawSwallow(heart, world.heartLevel, {body.x, body.y + size * 0.3F});
    drawOrbits(world, center, time, true);
    drawDemandAbove(world, body, time);
}

static void drawDashedOutline(const std::vector<Vector2>& outline, float time, Color color) {
    const std::size_t count = outline.size();
    const auto shift = static_cast<std::size_t>(time * 8.0F) % 4U;
    for (std::size_t i = 0; i < count; ++i) {
        if ((i + shift) % 4U < 2U) {
            DrawLineEx(outline[i], outline[(i + 1) % count], 1.6F, color);
        }
    }
}

static void drawGathering(Vector2 center, float progress, float time) {
    for (int i = 0; i < 8; ++i) {
        const float shifted = time * 0.5F + static_cast<float>(i) / 8.0F;
        const float phase = shifted - std::floor(shifted);
        const float angle = static_cast<float>(i) * tau / 8.0F + phase * 1.5F;
        const Vector2 mote = polar(center, angle, 48.0F * (1.0F - phase));
        DrawCircleV(mote, 1.2F + progress * 1.5F,
                    fade(heartGold, phase * (0.3F + progress * 0.6F)));
    }
}

void drawHeartGhost(const World& world, float time) {
    const Vector2 center = toPx(tileCenter(world.heartHome));
    const float progress = reformProgress(world.heartTimer);
    const float shimmer = 0.6F + 0.4F * std::sin(time * 3.0F);
    const Vector2 body = bodyCenter(center, heartSize);
    const std::vector<Vector2> outline = heartOutline(body, heartSize);
    drawGlow(center, 30.0F + progress * 40.0F, fade(heartGold, 0.08F + progress * 0.25F));
    const float top = body.y - heartSize * 0.3F;
    const float bottom = body.y + heartSize;
    fillShapeRows(outline, bottom - (bottom - top) * progress, bottom,
                  fade(heartGold, 0.18F + progress * 0.3F));
    drawDashedOutline(outline, time, fade(heartWhite, 0.4F * shimmer + 0.35F));
    DrawRing(center, 36.0F, 39.0F, 0, 360, 64, fade(heartGold, 0.12F));
    DrawRing(center, 36.0F, 39.0F, -90.0F, -90.0F + 360.0F * progress, 64,
             fade(heartGold, 0.6F + 0.4F * shimmer));
    drawGathering(center, progress, time);
}

static Rune runeOf(Element element) {
    switch (element) {
    case Element::Fire:
        return Rune::Fire;
    case Element::Water:
        return Rune::Water;
    case Element::Earth:
        return Rune::Earth;
    case Element::Air:
        return Rune::Air;
    default:
        return Rune::None;
    }
}

void drawElementSigil(Element element, Vector2 center, float size, float alpha) {
    const Color color = elementColor(element);
    const Rune rune = runeOf(element);
    if (rune != Rune::None) {
        drawRune(rune, center, size, fade(color, alpha));
        return;
    }
    if (element == Element::Raw) {
        DrawCircleV(center, size * 0.5F, fade(color, alpha));
        return;
    }
    const auto [first, second] = elementParts(element);
    DrawCircleV(center, size * 0.95F, fade(color, 0.35F * alpha));
    drawRune(runeOf(first), {center.x - size * 0.45F, center.y}, size * 0.48F,
             fade(mix(elementColor(first), WHITE, 0.2F), alpha));
    drawRune(runeOf(second), {center.x + size * 0.45F, center.y}, size * 0.48F,
             fade(mix(elementColor(second), WHITE, 0.2F), alpha));
}

void drawDemandBadge(const Demand& demand, Vector2 center, float radius, float time) {
    const Color color = elementColor(demand.element);
    const float progress = demandProgress(demand);
    const float pulse = 0.5F + 0.5F * std::sin(time * 3.0F);
    drawGlow(center, radius * 2.2F, fade(color, 0.25F + pulse * 0.1F));
    DrawCircleV(center, radius, Color{12, 11, 24, 235});
    DrawRing(center, radius - 0.5F, radius + 2.5F, 0, 360, 48, fade(color, 0.2F));
    DrawRing(center, radius - 0.5F, radius + 2.5F, -90.0F, -90.0F + 360.0F * progress, 48, color);
    const Vector2 tip = polar(center, -tau / 4.0F + progress * tau, radius + 1.0F);
    DrawCircleV(tip, 2.2F, mix(color, WHITE, 0.6F));
    drawElementSigil(demand.element, center, radius * 0.55F, 1.0F);
}

void drawEssenceCrystal(Vector2 center, float size, Color color) {
    const Vector2 top{center.x, center.y - size};
    const Vector2 bottom{center.x, center.y + size};
    const Vector2 left{center.x - size * 0.62F, center.y - size * 0.15F};
    const Vector2 right{center.x + size * 0.62F, center.y - size * 0.15F};
    const Vector2 waist{center.x, center.y - size * 0.15F};
    drawTriangleAny(top, left, waist, mix(color, WHITE, 0.55F));
    drawTriangleAny(top, waist, right, color);
    drawTriangleAny(left, bottom, waist, mix(color, BLACK, 0.25F));
    drawTriangleAny(waist, bottom, right, mix(color, BLACK, 0.45F));
}

} // namespace ley
