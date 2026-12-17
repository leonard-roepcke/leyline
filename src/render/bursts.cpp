#include <algorithm>
#include <cmath>

#include "core/random.hpp"
#include "render/heart.hpp"
#include "render/machines.hpp"
#include "render/palette.hpp"
#include "render/shapes.hpp"

namespace ley {

static constexpr Color crackRed{255, 70, 90, 255};

static float easeOut(float amount) {
    const float rest = 1.0F - std::clamp(amount, 0.0F, 1.0F);
    return 1.0F - rest * rest * rest;
}

static void drawCrackRays(Vector2 center, float phase) {
    const float alpha = 1.0F - phase;
    for (int i = 0; i < 9; ++i) {
        const float angle = static_cast<float>(i) * tau / 9.0F + 0.3F;
        Vector2 previous = center;
        const float reach = 20.0F + easeOut(phase * 3.0F) * 70.0F;
        for (int step = 1; step <= 4; ++step) {
            const float jitter = (unitHash(29, i, step, 1) - 0.5F) * 0.7F;
            const Vector2 next =
                polar(center, angle + jitter, reach * static_cast<float>(step) / 4.0F);
            DrawLineEx(previous, next, 3.0F * alpha, fade(mix(heartWhite, crackRed, phase), alpha));
            previous = next;
        }
    }
}

static void drawFlyingShard(Vector2 center, float phase) {
    if (phase < 0.45F) {
        const float flight = phase / 0.45F;
        const Vector2 spot{center.x + flight * 60.0F,
                           center.y - 50.0F * flight + 70.0F * flight * flight};
        drawShard(spot, 9.0F, -tau / 4.0F + flight * 6.0F, true, 0.0F);
        return;
    }
    const float scatter = (phase - 0.45F) / 0.55F;
    const Vector2 impact{center.x + 60.0F, center.y + 20.0F};
    for (int i = 0; i < 6; ++i) {
        const float angle = -tau / 2.0F + static_cast<float>(i) * tau / 10.0F;
        const Vector2 spot = polar(impact, angle, easeOut(scatter) * 26.0F);
        drawKite({spot.x, spot.y + scatter * scatter * 18.0F}, angle + scatter * 5.0F, 4.0F, 2.0F,
                 3.0F, fade(heartGold, 1.0F - scatter));
    }
    drawGlow(impact, 24.0F, fade(crackRed, 0.6F * (1.0F - scatter)));
}

void drawShatter(const Flourish& item) {
    const Vector2 center = toPx(item.pos);
    const float phase = std::clamp(item.age / 1.8F, 0.0F, 1.0F);
    const float alpha = 1.0F - phase;
    drawGlow(center, 90.0F + phase * 60.0F, fade(crackRed, 0.5F * alpha * alpha));
    const float radius = easeOut(phase) * 6.0F * tilePx;
    DrawRing(center, std::max(0.0F, radius - 10.0F * alpha), radius, 0, 360, 72,
             fade(mix(crackRed, heartGold, 0.4F), alpha));
    drawCrackRays(center, phase);
    drawFlyingShard(center, phase);
}

void drawUnlock(const Flourish& item) {
    const Vector2 center = toPx(item.pos);
    const float phase = std::clamp(item.age / 2.6F, 0.0F, 1.0F);
    const float alpha = phase < 0.75F ? 1.0F : (1.0F - phase) / 0.25F;
    const float ring = easeOut(phase * 2.0F) * 60.0F;
    DrawRing(center, std::max(0.0F, ring - 4.0F), ring, 0, 360, 48,
             fade(Color{120, 255, 230, 255}, std::max(0.0F, 1.0F - phase * 2.0F)));
    const std::vector<Kind> kinds = unlockedAt(item.value);
    const auto count = static_cast<float>(kinds.size());
    for (std::size_t i = 0; i < kinds.size(); ++i) {
        const float offset = (static_cast<float>(i) - (count - 1.0F) / 2.0F) * 36.0F;
        const Vector2 spot{center.x + offset * easeOut(phase * 2.0F),
                           center.y - 20.0F - easeOut(phase * 1.5F) * 60.0F};
        const Color color = kindColor(kinds[i]);
        drawGlow(spot, 30.0F, fade(color, 0.45F * alpha));
        DrawCircleV(spot, 15.0F, fade(Color{11, 11, 22, 230}, alpha));
        DrawRing(spot, 14.0F, 16.0F, 0, 360, 32, fade(color, alpha));
        drawKindIcon(kinds[i], spot, 10.0F, fade(color, alpha));
    }
}

} // namespace ley
