#include <algorithm>
#include <cmath>

#include "render/fx.hpp"
#include "render/heart.hpp"
#include "render/machines.hpp"
#include "render/palette.hpp"
#include "render/shapes.hpp"

namespace ley {

static void drawFlames(Vector2 center, Color color, float time, float energy) {
    for (int i = 0; i < 8; ++i) {
        const float angle = static_cast<float>(i) * tau / 8.0F + std::sin(time * 1.3F) * 0.1F;
        const float flicker = 0.5F + 0.5F * std::sin(time * 13.0F + static_cast<float>(i) * 2.1F);
        const float length = 2.5F + (2.0F + 3.5F * flicker) * energy;
        drawSpike(polar(center, angle, 13.0F), angle, length, 4.2F, fade(color, 0.85F));
        drawSpike(polar(center, angle, 13.0F), angle, length * 0.55F, 2.2F,
                  fade(Color{255, 230, 140, 255}, 0.9F));
    }
}

static void drawWaves(Vector2 center, Color color, float time, float energy) {
    constexpr int segments = 36;
    for (int i = 0; i < segments; ++i) {
        const float from = static_cast<float>(i) * tau / segments;
        const float to = static_cast<float>(i + 1) * tau / segments;
        const auto edge = [&](float angle) {
            return polar(center, angle, 14.0F + std::sin(angle * 6.0F + time * 3.0F) * 1.4F);
        };
        DrawLineEx(edge(from), edge(to), 2.0F, fade(color, 0.85F));
    }
    for (int i = 0; i < 2; ++i) {
        const float shifted = time * (0.4F + energy * 0.5F) + static_cast<float>(i) * 0.5F;
        const float phase = shifted - std::floor(shifted);
        const float radius = 4.0F + phase * 8.0F;
        DrawRing(center, radius - 0.6F, radius + 0.6F, 0, 360, 24,
                 fade(color, 0.6F * (1.0F - phase)));
    }
}

static void drawGrinders(Vector2 center, Color color, float time, float energy) {
    const float turn = time * (0.3F + energy * 1.2F);
    for (int i = 0; i < 8; ++i) {
        const float angle = turn + static_cast<float>(i) * tau / 8.0F;
        DrawPoly(polar(center, angle, 13.0F), 4, 2.8F, angle * 57.3F, mix(color, BLACK, 0.2F));
    }
    for (int i = 0; i < 5; ++i) {
        const float angle = -turn * 1.4F + static_cast<float>(i) * tau / 5.0F;
        DrawPoly(polar(center, angle, 10.0F), 3, 1.8F, angle * 57.3F, fade(color, 0.7F));
    }
}

static void drawWhirl(Vector2 center, Color color, float time, float energy) {
    const float turn = time * (1.5F + energy * 4.0F);
    for (int i = 0; i < 3; ++i) {
        drawSpiralArm(center, 4.0F, 14.0F, turn + static_cast<float>(i) * tau / 3.0F, 2.2F, 2.4F,
                      fade(color, 0.85F));
    }
}

static void drawElementMotion(Element element, Vector2 center, float time, float energy) {
    const Color color = elementColor(element);
    switch (element) {
    case Element::Fire:
        drawFlames(center, color, time, energy);
        break;
    case Element::Water:
        drawWaves(center, color, time, energy);
        break;
    case Element::Earth:
        drawGrinders(center, color, time, energy);
        break;
    default:
        drawWhirl(center, color, time, energy);
        break;
    }
}

static void drawSwirlIn(Vector2 center, Color color, float time) {
    for (int i = 0; i < 4; ++i) {
        const float shifted = time * 1.2F + static_cast<float>(i) / 4.0F;
        const float phase = shifted - std::floor(shifted);
        const float angle = static_cast<float>(i) * tau / 4.0F + phase * 4.0F;
        DrawCircleV(polar(center, angle, 12.0F * (1.0F - phase) + 3.0F),
                    1.4F + 1.6F * (1.0F - phase),
                    fade(mix(color, WHITE, 0.2F), 0.4F + 0.6F * phase));
    }
}

static void drawInfusing(const Structure& infuser, Vector2 center, float progress, float time) {
    const Orb orb = infuser.inputs.front();
    const Orb result{react(orb.element, infuser.tint), orb.power};
    drawOrb(orb, center, 1.5F);
    const float fill = orbRadius(orbTier(orb)) * 1.5F * progress;
    DrawCircleV(center, fill, elementColor(result.element));
    DrawCircleV(center, fill * 0.4F, mix(elementColor(result.element), WHITE, 0.7F));
    drawSwirlIn(center, elementColor(infuser.tint), time);
}

static void drawRelease(const Structure& infuser, Vector2 center, float flash) {
    const Color color = elementColor(infuser.tint);
    const float radius = 5.0F + (1.0F - flash) * 12.0F;
    DrawRing(center, radius - 1.5F, radius, 0, 360, 32, fade(color, flash));
    drawGlow(center, 20.0F, fade(color, 0.6F * flash));
}

static Rune elementRune(Element element) {
    switch (element) {
    case Element::Fire:
        return Rune::Fire;
    case Element::Water:
        return Rune::Water;
    case Element::Earth:
        return Rune::Earth;
    default:
        return Rune::Air;
    }
}

static void drawEmblem(Element element, Vector2 center, float size, float alpha) {
    DrawCircleV(center, size * 1.25F, Color{10, 9, 20, 230});
    drawRune(elementRune(element), center, size, fade(elementColor(element), alpha));
}

void drawInfuser(const Structure& infuser, Vector2 center, float time) {
    const MachineCycle cycle = machineCycle(infuser);
    const Color color = elementColor(infuser.tint);
    const float energy = cycle.starved ? 0.2F : (cycle.working ? 1.0F : 0.55F);
    drawGlow(center, 24.0F + energy * 8.0F, fade(color, 0.1F + energy * 0.2F));
    DrawCircleV(center, 14.0F, mix(Color{10, 9, 20, 255}, color, 0.12F));
    drawElementMotion(infuser.tint, center, time, energy);
    DrawRing(center, 11.0F, 12.0F, 0, 360, 32, fade(color, 0.5F));
    if (infuser.inputs.empty()) {
        drawEmblem(infuser.tint, center, 5.5F, 0.6F + energy * 0.4F);
    } else {
        drawInfusing(infuser, center, cycle.working ? cycle.progress : 0.0F, time);
        drawEmblem(infuser.tint, {center.x + 10.0F, center.y - 10.0F}, 3.2F, 1.0F);
    }
    if (cycle.working && cycle.progress < 0.25F) {
        drawRelease(infuser, center, burstAmount(cycle.progress));
    }
}

void drawInfuserIcon(Element element, Vector2 center, float size, Color color) {
    const float thick = std::max(1.3F, size * 0.12F);
    DrawRing(center, size * 0.95F - thick, size * 0.95F, 0, 360, 28, color);
    drawRune(elementRune(element), center, size * 0.5F, color);
    const Vector2 plus{center.x + size * 0.85F, center.y - size * 0.85F};
    DrawCircleV(plus, size * 0.38F, Color{10, 9, 20, 230});
    DrawLineEx({plus.x - size * 0.25F, plus.y}, {plus.x + size * 0.25F, plus.y}, thick, WHITE);
    DrawLineEx({plus.x, plus.y - size * 0.25F}, {plus.x, plus.y + size * 0.25F}, thick, WHITE);
}

} // namespace ley
