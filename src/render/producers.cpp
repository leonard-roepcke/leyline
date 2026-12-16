#include <algorithm>
#include <cmath>

#include "render/palette.hpp"
#include "render/scene.hpp"
#include "render/shapes.hpp"
#include "render/structures.hpp"

namespace ley {

static constexpr Color basinColor{12, 30, 44, 255};

static void drawRipples(Vector2 center, float production, float time, Color cyan) {
    for (int i = 0; i < 3; ++i) {
        const float shifted = production + static_cast<float>(i) / 3.0F + time * 0.15F;
        const float phase = shifted - std::floor(shifted);
        const float radius = 3.0F + phase * 12.0F;
        DrawRing(center, radius - 0.8F, radius + 0.8F, 0, 360, 28,
                 fade(cyan, (1.0F - phase) * 0.8F));
    }
}

static void drawDroplets(Vector2 center, float time, Color cyan) {
    for (int i = 0; i < 5; ++i) {
        const float offset = static_cast<float>(i) / 5.0F;
        const float shifted = time * 0.7F + offset;
        const float phase = shifted - std::floor(shifted);
        const float angle = offset * tau + time * 0.4F;
        const float lift = std::sin(phase * tau / 2.0F) * 4.0F;
        const Vector2 drop = polar(center, angle, 2.0F + phase * 8.0F);
        DrawCircleV({drop.x, drop.y - lift}, 1.3F, fade(WHITE, 0.4F + (1.0F - phase) * 0.5F));
        DrawCircleV(drop, 0.9F, fade(cyan, 0.6F * (1.0F - phase)));
    }
}

void drawWell(const World& world, Tile tile, const Structure& well, float time) {
    const Element own = leylineElement(world, tile).value_or(Element::Raw);
    const Element next = wellElement(world, tile, static_cast<int>(well.energy));
    const WellTone tone{elementColor(own), elementColor(next),
                        static_cast<float>(wellPeriodAt(world, tile))};
    drawWellAt(well, toPx(tileCenter(tile)), time, tone);
}

void drawWellAt(const Structure& well, Vector2 center, float time, const WellTone& tone) {
    const float period = tone.period;
    const float production = 1.0F - std::clamp(static_cast<float>(well.timer) / period, 0.0F, 1.0F);
    const float swell = 0.5F + 0.5F * std::sin(production * tau);
    drawGlow(center, 26.0F + swell * 6.0F, fade(tone.next, 0.3F));
    DrawCircleV(center, 14.0F, mix(basinColor, tone.own, 0.12F));
    DrawRing(center, 13.0F, 15.0F, 0, 360, 32, fade(tone.own, 0.8F));
    drawRipples(center, production, time, tone.next);
    const float core = 3.5F + production * 2.5F;
    DrawCircleV(center, core + 1.5F, fade(tone.next, 0.85F));
    DrawCircleV(center, core * 0.7F, WHITE);
    drawDroplets(center, time, tone.own);
}

void drawRuneCircle(const Recipe& recipe, Vector2 center, float radius, float spin, Color tint) {
    int count = 0;
    for (const Rune rune : recipe) {
        count += rune == Rune::None ? 0 : 1;
    }
    DrawRing(center, radius - 0.8F, radius + 0.8F, 0, 360, 32, fade(tint, 0.6F));
    if (count == 0) {
        return;
    }
    int index = 0;
    for (const Rune rune : recipe) {
        if (rune == Rune::None) {
            continue;
        }
        const float angle = spin + static_cast<float>(index) * tau / static_cast<float>(count);
        const Vector2 spot = polar(center, angle, radius);
        DrawCircleV(spot, radius * 0.32F, {14, 14, 30, 255});
        drawRune(rune, spot, radius * 0.26F, runeColor(rune));
        ++index;
    }
}

static void drawInflow(const Structure& glyph, Vector2 center, float time) {
    const auto count = static_cast<float>(glyph.inputs.size());
    for (std::size_t i = 0; i < glyph.inputs.size(); ++i) {
        const float offset = static_cast<float>(i) / count;
        const float shifted = time * 0.9F + offset;
        const float phase = shifted - std::floor(shifted);
        const float angle = offset * tau - phase * 2.5F + time;
        drawOrb(glyph.inputs[i], polar(center, angle, 15.0F - phase * 11.0F),
                0.45F + 0.2F * (1.0F - phase));
    }
}

void drawGlyph(const World& world, const Structure& glyph, Vector2 center, float time) {
    const Recipe& recipe = world.recipes[static_cast<std::size_t>(glyph.slot)];
    const Color tint = elementColor(glyph.tint);
    const bool busy = glyph.timer > 0;
    const float spin = time * (busy ? 3.2F : 0.35F);
    const float flash = busy ? 0.5F + 0.5F * std::sin(time * 14.0F) : 0.0F;
    drawGlow(center, 22.0F + flash * 10.0F, fade(tint, 0.18F + flash * 0.35F));
    DrawCircleV(center, 14.5F, {16, 15, 34, 255});
    drawStarLines(center, 3, 7.0F, 3.5F, -spin * 0.7F, 1.2F, fade(tint, 0.55F + flash * 0.45F));
    DrawCircleLinesV(center, 7.0F, fade(tint, 0.5F));
    drawRuneCircle(recipe, center, 11.0F, spin, tint);
    DrawCircleV(center, 2.0F + flash * 2.0F, mix(tint, WHITE, 0.5F + flash * 0.5F));
    drawInflow(glyph, center, time);
}

} // namespace ley
