#include <algorithm>
#include <cmath>
#include <optional>

#include "render/fx.hpp"
#include "render/machines.hpp"
#include "render/palette.hpp"
#include "render/shapes.hpp"

namespace ley {

static constexpr Color chamberDark{14, 12, 30, 255};
static constexpr Color brass{150, 124, 210, 255};
static constexpr Color idleGrey{120, 116, 160, 255};
static constexpr float funnelAngles[] = {tau * 0.375F, tau * 0.625F};

static std::pair<std::optional<Orb>, std::optional<Orb>> pairOf(const std::vector<Orb>& inputs) {
    if (inputs.empty()) {
        return {};
    }
    const auto partner = std::ranges::find_if(
        inputs, [&inputs](const Orb& orb) { return orb.element != inputs.front().element; });
    return {inputs.front(), partner == inputs.end() ? std::nullopt : std::optional<Orb>{*partner}};
}

static void drawFunnel(Vector2 center, float angle, std::optional<Orb> orb, float glow) {
    const Color color = orb ? elementColor(orb->element) : idleGrey;
    const Vector2 mouth = polar(center, angle, 14.0F);
    const Vector2 side = polar({0, 0}, angle + tau / 4.0F, 1.0F);
    const Vector2 wideA{mouth.x + side.x * 6.0F, mouth.y + side.y * 6.0F};
    const Vector2 wideB{mouth.x - side.x * 6.0F, mouth.y - side.y * 6.0F};
    const Vector2 neck = polar(center, angle, 6.0F);
    const Vector2 neckA{neck.x + side.x * 2.5F, neck.y + side.y * 2.5F};
    const Vector2 neckB{neck.x - side.x * 2.5F, neck.y - side.y * 2.5F};
    drawTriangleAny(wideA, wideB, neckA, mix(chamberDark, color, 0.3F + glow * 0.3F));
    drawTriangleAny(wideB, neckB, neckA, mix(chamberDark, color, 0.3F + glow * 0.3F));
    DrawLineEx(wideA, neckA, 1.6F, fade(color, 0.9F));
    DrawLineEx(wideB, neckB, 1.6F, fade(color, 0.9F));
    DrawLineEx(wideA, wideB, 1.6F, fade(color, 0.9F));
}

static void drawWaiting(Vector2 center,
                        const std::pair<std::optional<Orb>, std::optional<Orb>>& pair, float pull,
                        float time) {
    const std::optional<Orb> orbs[] = {pair.first, pair.second};
    for (int i = 0; i < 2; ++i) {
        const float angle = funnelAngles[i] + pull * (time * 6.0F);
        const float radius = 11.0F - pull * 6.0F;
        if (const std::optional<Orb>& orb = orbs[i]; orb.has_value()) {
            drawOrb(orb.value(), polar(center, angle, radius), 0.6F);
        }
    }
}

static void drawFusion(const Structure& combiner, Vector2 center, float progress) {
    const float flash = burstAmount(progress);
    const Color color = elementColor(combiner.tint);
    drawGlow(center, 14.0F + flash * 18.0F, fade(color, 0.3F + flash * 0.5F));
    const float out = std::clamp(progress / 0.35F, 0.0F, 1.0F);
    if (out < 1.0F) {
        drawOrb({combiner.tint, 4}, {center.x + out * 14.0F, center.y}, 0.9F + flash * 0.4F);
    }
    if (flash > 0.0F) {
        drawStar(center, 4, 6.0F + flash * 10.0F, 1.5F, progress * 3.0F,
                 fade(mix(color, WHITE, 0.3F), flash));
    }
}

void drawCombiner(const Structure& combiner, Vector2 center, float time) {
    const MachineCycle cycle = machineCycle(combiner);
    const auto pair = pairOf(combiner.inputs);
    const float glow = cycle.starved ? 0.0F : 0.4F;
    const Color core = mix(idleGrey, elementColor(combiner.tint), cycle.starved ? 0.3F : 1.0F);
    drawGlow(center, 22.0F, fade(core, 0.15F + glow * 0.3F));
    DrawCircleV(center, 15.0F, fade(chamberDark, 0.85F));
    DrawRing(center, 14.0F, 15.5F, 0, 360, 32, fade(brass, 0.45F));
    for (int i = 0; i < 2; ++i) {
        drawFunnel(center, funnelAngles[i], i == 0 ? pair.first : pair.second, glow);
    }
    DrawRectangleRec({center.x + 6.0F, center.y - 3.5F, 9.0F, 7.0F}, mix(chamberDark, core, 0.5F));
    drawChevron({center.x + 15.0F, center.y}, 0.0F, 4.0F, 1.8F, fade(mix(core, WHITE, 0.3F), 0.9F));
    DrawPoly(center, 6, 8.5F, time * (cycle.working ? 90.0F : 10.0F), fade(brass, 0.7F));
    DrawPoly(center, 6, 7.0F, 0.0F, chamberDark);
    DrawCircleV(center, 3.0F, fade(core, 0.3F + glow * 0.5F));
    const bool ready = pair.second.has_value();
    drawWaiting(center, pair, cycle.working && ready ? cycle.progress : 0.0F, time);
    if (cycle.working) {
        drawFusion(combiner, center, cycle.progress);
    }
}

void drawCombinerIcon(Vector2 center, float size, Color color) {
    const float thick = std::max(1.3F, size * 0.12F);
    const Vector2 top{center.x - size * 0.7F, center.y - size * 0.6F};
    const Vector2 bottom{center.x - size * 0.7F, center.y + size * 0.6F};
    const Vector2 out{center.x + size * 0.45F, center.y};
    DrawLineEx(top, out, thick, fade(color, 0.7F));
    DrawLineEx(bottom, out, thick, fade(color, 0.7F));
    DrawCircleV(top, size * 0.28F, Color{255, 138, 61, 255});
    DrawCircleV(bottom, size * 0.28F, Color{61, 139, 255, 255});
    DrawCircleV(out, size * 0.42F, color);
    DrawCircleV(out, size * 0.18F, WHITE);
}

static Vector2 slotPoint(Vector2 center, int index, float squeeze) {
    const float angle = -tau / 4.0F + static_cast<float>(index) * tau / 3.0F;
    return polar(center, angle, 11.0F * (1.0F - squeeze * 0.6F));
}

static LeylineTier outputTier(const Structure& condenser) {
    if (condenser.inputs.empty()) {
        return LeylineTier::Red;
    }
    const int next = std::min(2, static_cast<int>(orbTier(condenser.inputs.front())) + 1);
    return static_cast<LeylineTier>(next);
}

static void drawFrame(Vector2 center, Color trim, float spin, float squeeze) {
    for (int i = 0; i < 3; ++i) {
        const Vector2 from = slotPoint(center, i, squeeze);
        const Vector2 to = slotPoint(center, (i + 1) % 3, squeeze);
        DrawLineEx(from, to, 3.0F, mix(chamberDark, trim, 0.5F));
        DrawLineEx(from, center, 2.0F, fade(trim, 0.5F));
    }
    drawDashedRing(center, 15.0F, 1.5F, 9, spin, fade(trim, 0.55F));
}

static void drawSlots(const Structure& condenser, Vector2 center, float squeeze) {
    const int filled = std::min(3, static_cast<int>(condenser.inputs.size()));
    for (int i = 0; i < 3; ++i) {
        const Vector2 spot = slotPoint(center, i, squeeze);
        DrawCircleV(spot, 4.8F, chamberDark);
        DrawRing(spot, 4.2F, 5.2F, 0, 360, 16, fade(brass, 0.5F));
        if (i < filled) {
            drawOrb(condenser.inputs[static_cast<std::size_t>(i)], spot, 0.6F);
        }
    }
}

static void drawCondensed(const Structure& condenser, Vector2 center, float progress,
                          LeylineTier tier) {
    const float flash = burstAmount(progress);
    const Color color = tierColor(tier);
    drawGlow(center, 12.0F + flash * 26.0F, fade(color, 0.3F + flash * 0.6F));
    const float out = std::clamp((progress - 0.1F) / 0.3F, 0.0F, 1.0F);
    if (out < 1.0F) {
        drawOrb({condenser.tint, tierPower(tier)}, {center.x + out * 16.0F, center.y + out * 4.0F},
                1.0F + flash * 0.5F);
    }
}

void drawCondenser(const Structure& condenser, Vector2 center, float time) {
    const MachineCycle cycle = machineCycle(condenser);
    const LeylineTier tier = outputTier(condenser);
    const Color trim = mix(idleGrey, tierColor(tier), cycle.starved ? 0.35F : 1.0F);
    const float squeeze = cycle.working ? burstAmount(cycle.progress) : 0.0F;
    drawGlow(center, 22.0F, fade(trim, cycle.starved ? 0.08F : 0.2F));
    DrawCircleV(center, 14.5F, chamberDark);
    drawFrame(center, trim, time * (cycle.working ? 1.6F : 0.2F), squeeze);
    if (cycle.working) {
        DrawRing(center, 16.5F, 18.0F, -90.0F, -90.0F + 360.0F * cycle.progress, 40,
                 fade(trim, 0.7F));
    }
    drawSlots(condenser, center, squeeze);
    DrawCircleV(center, 3.2F, fade(mix(trim, WHITE, 0.4F), 0.5F + squeeze * 0.5F));
    if (cycle.working) {
        drawCondensed(condenser, center, cycle.progress, tier);
    }
}

void drawCondenserIcon(Vector2 center, float size, Color color) {
    for (int i = 0; i < 3; ++i) {
        const float angle = -tau / 4.0F + static_cast<float>(i) * tau / 3.0F;
        DrawCircleV(polar(center, angle, size * 0.85F), size * 0.2F, fade(color, 0.8F));
        drawChevron(polar(center, angle, size * 0.5F), angle + tau / 2.0F, size * 0.22F,
                    std::max(1.2F, size * 0.1F), color);
    }
    DrawCircleV(center, size * 0.36F, color);
    DrawRing(center, size * 0.36F, size * 0.48F, 0, 360, 20, mix(color, WHITE, 0.5F));
}

} // namespace ley
