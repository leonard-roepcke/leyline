#include <algorithm>
#include <cmath>

#include "render/palette.hpp"
#include "render/shapes.hpp"
#include "render/structures.hpp"

namespace ley {

static constexpr Color gold{255, 214, 120, 255};
static constexpr Color violet{170, 120, 255, 255};

void drawBeacon(const Structure& beacon, Vector2 center, float time) {
    const float strength = std::clamp(beacon.energy / 120.0F, 0.0F, 1.0F);
    const float breath = 1.0F + 0.1F * std::sin(time * 1.8F);
    const float reach = beaconRadius(beacon.energy) * tilePx * breath;
    drawGlow(center, reach * 0.6F, fade(gold, 0.07F + strength * 0.05F));
    DrawRing(center, reach - 1.0F, reach + 1.0F, 0, 360, 72, fade(gold, 0.08F + strength * 0.1F));
    drawGlow(center, 20.0F + strength * 14.0F * breath, fade(gold, 0.5F));
    constexpr int rays = 12;
    for (int i = 0; i < rays; ++i) {
        const float angle = static_cast<float>(i) * tau / rays + time * 0.2F;
        const float length = (7.0F + strength * 12.0F) * breath * (i % 2 == 0 ? 1.0F : 0.55F);
        drawSpike(polar(center, angle, 5.0F), angle, length, 3.0F, fade(gold, 0.85F));
    }
    DrawCircleV(center, 6.5F, gold);
    drawStar(center, 4, 6.0F, 2.2F, -time * 0.3F, mix(gold, WHITE, 0.7F));
    DrawCircleV(center, 2.0F, WHITE);
}

static void drawLeafyVine(Vector2 center, float angle, float length, float sway, Color green) {
    drawVine(center, angle, length, sway, 3.2F, green);
    const Vector2 leaf = vinePoint(center, angle, length, sway, 0.55F);
    DrawCircleV(polar(leaf, angle + tau / 4.0F, 2.0F), 1.8F, mix(green, BLACK, 0.2F));
    const Vector2 tip = vinePoint(center, angle, length, sway, 1.0F);
    drawGlow(tip, 6.0F, fade(green, 0.6F));
    DrawCircleV(tip, 1.9F, mix(green, WHITE, 0.5F));
}

void drawGrower(const Structure& grower, Vector2 center, float time) {
    const Color green = elementColor(Element::Life);
    const Color root = mix(elementColor(Element::Earth), BLACK, 0.2F);
    const float progress = std::clamp(grower.energy / growCost, 0.0F, 1.0F);
    const float facing = dirAngle(grower.dir);
    drawGlow(center, 16.0F + progress * 10.0F, fade(green, 0.2F + progress * 0.2F));
    for (const float side : {-0.7F, 0.7F}) {
        drawVine(center, facing + tau / 2.0F + side, 11.0F, side * 0.6F, 2.4F, root);
    }
    for (int i = 0; i < 3; ++i) {
        const float spread = static_cast<float>(i - 1) * 0.6F;
        const float sway = 0.45F * std::sin(time * 1.2F + static_cast<float>(i) * 1.7F);
        const float length = 9.0F + progress * 14.0F + (i == 1 ? 3.0F : 0.0F);
        drawLeafyVine(center, facing + spread, length, sway, green);
    }
    DrawCircleV(center, 7.0F, {18, 40, 24, 255});
    DrawRing(center, 5.5F, 7.5F, 0, 360, 20, green);
    DrawCircleV(center, 1.5F + progress * 2.5F, mix(green, WHITE, 0.4F));
}

static void drawPortalExit(Vector2 center, float facing, float time) {
    drawGlow(center, 30.0F + 6.0F * std::sin(time * 6.0F), fade(violet, 0.6F));
    for (int i = 0; i < 3; ++i) {
        const float shifted = time * 1.5F + static_cast<float>(i) / 3.0F;
        const float phase = shifted - std::floor(shifted);
        drawChevron(polar(center, facing, 16.0F + phase * 18.0F), facing, 5.0F, 2.0F,
                    fade(mix(violet, WHITE, 0.5F), 1.0F - phase));
    }
}

void drawPortal(const Structure& portal, Vector2 center, float time) {
    const float charge = std::clamp(portal.energy / portalCharge, 0.0F, 1.0F);
    const bool open = charge >= 1.0F;
    const float facing = dirAngle(portal.dir);
    const float spin = time * (1.0F + charge * 4.0F);
    drawGlow(center, 18.0F + charge * 14.0F, fade(violet, 0.2F + charge * 0.4F));
    DrawCircleV(center, 14.0F, {14, 8, 30, 255});
    const Color arm = mix(violet, elementColor(Element::Air), 0.25F);
    for (int i = 0; i < 5; ++i) {
        drawSpiralArm(center, 2.0F, 13.5F, spin + static_cast<float>(i) * tau / 5.0F, 2.6F, 2.4F,
                      fade(arm, 0.3F + charge * 0.6F));
    }
    DrawCircleV(center, 1.5F + charge * 7.5F,
                fade(mix(violet, WHITE, 0.4F), 0.35F + charge * 0.5F));
    DrawRing(center, 13.0F, 15.5F, 0, 360, 36, mix(violet, BLACK, 0.25F));
    DrawRing(center, 13.0F, 15.5F, -90.0F, -90.0F + 360.0F * charge, 36, violet);
    drawSpike(polar(center, facing, 14.0F), facing, 6.0F, 8.0F, violet);
    if (open) {
        DrawCircleV(center, 5.0F, WHITE);
        drawPortalExit(center, facing, time);
    }
}

} // namespace ley
