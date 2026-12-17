#include <algorithm>
#include <cmath>

#include "render/fx.hpp"
#include "render/heart.hpp"
#include "render/machines.hpp"
#include "render/palette.hpp"
#include "render/shapes.hpp"

namespace ley {

static constexpr Color altarDark{38, 26, 10, 255};
static constexpr Color altarRim{150, 104, 34, 255};
static constexpr Color coinGold{255, 200, 80, 255};

static void drawAltar(Vector2 center, float glow) {
    drawGlow(center, 24.0F + glow * 14.0F, fade(coinGold, 0.12F + glow * 0.35F));
    DrawPoly(center, 8, 15.5F, 22.5F, altarRim);
    DrawPoly(center, 8, 13.5F, 22.5F, altarDark);
    for (int i = 0; i < 8; ++i) {
        const float angle = static_cast<float>(i) * tau / 8.0F;
        DrawCircleV(polar(center, angle, 12.0F), 1.1F, fade(coinGold, 0.35F + glow * 0.5F));
    }
    DrawCircleV(center, 8.0F, mix(altarDark, coinGold, 0.18F));
}

static void drawCoin(Vector2 center, float shine, float dim) {
    const Color face = mix(fade(coinGold, 0.45F), coinGold, 1.0F - dim);
    DrawCircleV(center, 6.4F, mix(face, BLACK, 0.35F));
    DrawCircleV(center, 5.4F, face);
    drawEssenceCrystal(center, 3.6F, mix(mix(face, BLACK, 0.3F), WHITE, shine * 0.6F));
}

static void drawPress(Vector2 center, float lift, float flash) {
    const float half = 7.5F + lift * 3.5F;
    const Vector2 shadow{center.x + lift * 3.0F, center.y + lift * 4.0F};
    DrawRectangleLinesEx({shadow.x - half, shadow.y - half, half * 2.0F, half * 2.0F}, 2.5F,
                         fade(BLACK, 0.35F * lift));
    const Color steel = mix(Color{190, 150, 80, 255}, WHITE, flash * 0.7F);
    const Vector2 top{center.x, center.y - lift * 2.0F};
    DrawRectangleLinesEx({top.x - half, top.y - half, half * 2.0F, half * 2.0F}, 2.5F, steel);
    for (const float sideX : {-1.0F, 1.0F}) {
        for (const float sideY : {-1.0F, 1.0F}) {
            DrawCircleV({top.x + sideX * half, top.y + sideY * half}, 1.8F, steel);
        }
    }
}

static void drawQueue(const Structure& mint, Vector2 center, const MachineCycle& cycle) {
    const std::size_t count = std::min<std::size_t>(mint.inputs.size(), 3);
    for (std::size_t i = 0; i < count; ++i) {
        const float lead = std::clamp((cycle.progress - 0.55F) / 0.45F, 0.0F, 1.0F);
        const float drop = i == 0 && cycle.working ? lead : 0.0F;
        const Vector2 slot = polar(center, tau * (0.56F + static_cast<float>(i) * 0.085F), 18.0F);
        const Vector2 spot{slot.x + (center.x - slot.x) * drop,
                           slot.y + (center.y - slot.y) * drop};
        drawOrb(mint.inputs[i], spot, 0.55F * (1.0F - drop * 0.5F));
    }
}

static void drawPopping(Vector2 center, float progress) {
    if (progress >= 0.45F) {
        return;
    }
    const float phase = progress / 0.45F;
    for (int i = 0; i < 5; ++i) {
        const float spread = (static_cast<float>(i) - 2.0F) * 0.55F;
        const float across = spread * 18.0F * phase;
        const float rise = 26.0F * phase - 30.0F * phase * phase;
        const Vector2 spot{center.x + across, center.y - 6.0F - rise};
        drawEssenceCrystal(spot, 3.2F * (1.0F - phase * 0.4F),
                           fade(mix(coinGold, WHITE, 0.4F), 1.0F - phase * phase));
    }
}

void drawMint(const Structure& mint, Vector2 center, float time) {
    const MachineCycle cycle = machineCycle(mint);
    const float flash = cycle.working ? burstAmount(cycle.progress) : 0.0F;
    const float hum = cycle.starved ? 0.0F : 0.25F + 0.1F * std::sin(time * 4.0F);
    drawAltar(center, std::max(hum, flash));
    drawCoin(center, flash, cycle.starved ? 1.0F : 0.0F);
    if (flash > 0.0F) {
        DrawRing(center, 8.0F + (1.0F - flash) * 12.0F, 9.5F + (1.0F - flash) * 12.0F, 0, 360, 32,
                 fade(coinGold, flash));
    }
    drawPress(center, cycle.working ? stampLift(cycle.progress) : 1.0F, flash);
    drawQueue(mint, center, cycle);
    if (cycle.working) {
        drawPopping(center, cycle.progress);
    }
}

void drawMintIcon(Vector2 center, float size, Color color) {
    const float thick = std::max(1.4F, size * 0.13F);
    DrawRectangleLinesEx(
        {center.x - size * 0.85F, center.y - size * 0.85F, size * 1.7F, size * 1.7F}, thick,
        fade(color, 0.7F));
    DrawCircleV(center, size * 0.6F, color);
    drawEssenceCrystal(center, size * 0.42F, mix(color, BLACK, 0.45F));
    for (const float side : {-1.0F, 1.0F}) {
        drawEssenceCrystal({center.x + side * size * 0.95F, center.y - size * 1.0F}, size * 0.22F,
                           mix(color, WHITE, 0.4F));
    }
}

} // namespace ley
