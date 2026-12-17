#include <algorithm>
#include <cmath>

#include "render/fx.hpp"
#include "render/heart.hpp"
#include "render/machines.hpp"
#include "render/palette.hpp"
#include "render/shapes.hpp"

namespace ley {

static constexpr Color domeDark{12, 28, 36, 255};
static constexpr Color scholarTeal{120, 255, 230, 255};
static constexpr float badgeLift = 30.0F;

Vector2 tiltedPoint(Vector2 center, float radius, float squash, float tilt, float angle) {
    const float across = std::cos(angle) * radius;
    const float down = std::sin(angle) * radius * squash;
    return {center.x + across * std::cos(tilt) - down * std::sin(tilt),
            center.y + across * std::sin(tilt) + down * std::cos(tilt)};
}

void drawTiltedRing(Vector2 center, float radius, float squash, float tilt, float thick,
                    Color color) {
    constexpr int segments = 28;
    for (int i = 0; i < segments; ++i) {
        const float from = static_cast<float>(i) * tau / segments;
        const float to = static_cast<float>(i + 1) * tau / segments;
        DrawLineEx(tiltedPoint(center, radius, squash, tilt, from),
                   tiltedPoint(center, radius, squash, tilt, to), thick, color);
    }
}

static void drawDial(Vector2 center, float glow) {
    drawGlow(center, 22.0F + glow * 10.0F, fade(scholarTeal, 0.1F + glow * 0.3F));
    DrawCircleV(center, 15.0F, mix(domeDark, scholarTeal, 0.25F));
    DrawCircleV(center, 13.5F, domeDark);
    for (int i = 0; i < 12; ++i) {
        const float angle = static_cast<float>(i) * tau / 12.0F;
        const float inner = i % 3 == 0 ? 10.0F : 11.5F;
        DrawLineEx(polar(center, angle, inner), polar(center, angle, 13.0F), 1.0F,
                   fade(scholarTeal, 0.45F + glow * 0.4F));
    }
}

static void drawAstrolabe(Vector2 center, float spin, Color lens, float glow) {
    const Color brass = mix(Color{220, 190, 120, 255}, WHITE, glow * 0.4F);
    for (int i = 0; i < 2; ++i) {
        const float tilt = spin * (i == 0 ? 1.0F : -0.7F) + static_cast<float>(i) * 1.2F;
        drawTiltedRing(center, 10.0F - static_cast<float>(i) * 1.5F, 0.38F, tilt, 1.4F,
                       fade(brass, 0.85F));
        const Vector2 bead =
            tiltedPoint(center, 10.0F - static_cast<float>(i) * 1.5F, 0.38F, tilt, spin * 2.3F);
        DrawCircleV(bead, 1.8F, i == 0 ? lens : WHITE);
    }
    DrawCircleV(center, 4.8F, mix(lens, BLACK, 0.5F));
    DrawCircleV(center, 3.6F, lens);
    DrawCircleV({center.x - 1.2F, center.y - 1.2F}, 1.3F, fade(WHITE, 0.8F));
}

static void drawStudyBeam(const Structure& lab, Vector2 center, Vector2 badge, float progress) {
    if (progress >= 0.5F) {
        return;
    }
    const float phase = progress / 0.5F;
    const Color color = elementColor(lab.tint);
    DrawLineEx(center, badge, 3.0F * (1.0F - phase), fade(color, 0.5F * (1.0F - phase)));
    const Vector2 spot{center.x, center.y + (badge.y - center.y) * phase};
    drawOrb({lab.tint, 4}, spot, 0.6F);
}

static void drawBadge(const World& world, Vector2 center, float time) {
    const Vector2 badge{center.x, center.y - badgeLift + std::sin(time * 1.6F) * 1.5F};
    drawChevron({badge.x, badge.y + 15.0F}, tau / 4.0F, 3.0F, 1.4F,
                fade(elementColor(world.demand.element), 0.6F));
    drawDemandBadge(world.demand, badge, 10.0F, time);
    const Color tier = tierColor(world.demand.tier);
    DrawRing(badge, 13.0F, 14.2F, 0, 360, 32, fade(tier, 0.8F));
}

void drawLab(const World& world, const Structure& lab, Vector2 center, float time) {
    const MachineCycle cycle = machineCycle(lab);
    const float glow = cycle.working ? burstAmount(cycle.progress * 0.5F) : 0.0F;
    const float pace = cycle.starved ? 0.25F : (cycle.working ? 2.2F : 0.8F);
    drawDial(center, std::max(glow, cycle.starved ? 0.0F : 0.2F));
    const Color lens = elementColor(world.demand.element);
    drawAstrolabe(center, time * pace, cycle.starved ? fade(lens, 0.5F) : lens, glow);
    if (cycle.working) {
        drawStudyBeam(lab, center, {center.x, center.y - badgeLift}, cycle.progress);
    }
    drawBadge(world, center, time);
}

void drawLabIcon(Vector2 center, float size, Color color) {
    const float thick = std::max(1.2F, size * 0.1F);
    DrawRing(center, size * 0.85F - thick, size * 0.85F, 0, 360, 28, fade(color, 0.6F));
    drawTiltedRing(center, size * 0.7F, 0.38F, 0.6F, thick, color);
    drawTiltedRing(center, size * 0.7F, 0.38F, -0.6F, thick, color);
    DrawCircleV(center, size * 0.26F, color);
    DrawCircleV(center, size * 0.12F, WHITE);
}

} // namespace ley
