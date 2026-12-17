#include <bit>
#include <cmath>

#include "render/palette.hpp"
#include "render/scene.hpp"
#include "render/shapes.hpp"
#include "render/structures.hpp"

namespace ley {

static constexpr Color rimColor{52, 46, 104, 255};
static constexpr Color bedColor{18, 16, 40, 255};
static constexpr Color energyColor{120, 214, 255, 255};
static constexpr Color gemColor{196, 160, 255, 255};
static constexpr float pulseSpeed = 1.05F;

static Vector2 edgePoint(Vector2 center, Dir dir, float reach) {
    return {center.x + static_cast<float>(dirCol(dir)) * reach,
            center.y + static_cast<float>(dirRow(dir)) * reach};
}

static Vector2 lerpPoint(Vector2 from, Vector2 to, float amount) {
    return {from.x + (to.x - from.x) * amount, from.y + (to.y - from.y) * amount};
}

static float energyOf(const ConnectorView& view) {
    if (view.exits != 0) {
        return 1.0F;
    }
    return view.spill != 0 ? 0.45F : 0.12F;
}

static void drawArm(Vector2 center, Dir dir, float energy) {
    const Vector2 edge = edgePoint(center, dir, tilePx / 2.0F);
    DrawLineEx(center, edge, 13.0F, rimColor);
    DrawLineEx(center, edge, 8.0F, bedColor);
    DrawLineEx(center, edge, 3.5F, fade(energyColor, 0.25F + 0.45F * energy));
    DrawLineEx(center, edge, 1.2F, fade(WHITE, 0.15F + 0.5F * energy));
}

static void drawHub(Vector2 center, int degree, float energy, float time) {
    if (degree >= 3) {
        drawGlow(center, 15.0F, fade(gemColor, 0.25F + 0.3F * energy));
        DrawPoly(center, 4, 10.0F, 45.0F, rimColor);
        DrawPoly(center, 4, 7.0F, 45.0F, bedColor);
        const float shine = 0.55F + 0.45F * std::sin(time * 3.0F);
        DrawPoly(center, 4, 5.0F, 45.0F,
                 fade(mix(gemColor, WHITE, 0.3F * shine), 0.5F + energy * 0.5F));
        return;
    }
    DrawCircleV(center, degree == 2 ? 6.5F : 7.5F, rimColor);
    DrawCircleV(center, degree == 2 ? 4.0F : 5.0F, bedColor);
    DrawCircleV(center, degree == 2 ? 1.75F : 2.6F, fade(energyColor, 0.25F + 0.45F * energy));
}

static void drawPulses(const ConnectorView& view, Vector2 center, float time) {
    if (view.spill == 0) {
        return;
    }
    const float shifted = time * pulseSpeed;
    const float phase = shifted - std::floor(shifted);
    const float alpha = view.exits != 0 ? 0.9F : 0.3F;
    for (const Dir dir : allDirs) {
        if ((view.links & dirBit(dir)) == 0) {
            continue;
        }
        const bool outward = (view.spill & dirBit(dir)) != 0;
        if (outward != (phase >= 0.5F)) {
            continue;
        }
        const Vector2 edge = edgePoint(center, dir, tilePx / 2.0F);
        const float along = outward ? (phase - 0.5F) * 2.0F : phase * 2.0F;
        const Vector2 point =
            outward ? lerpPoint(center, edge, along) : lerpPoint(edge, center, along);
        drawGlow(point, 6.0F, fade(energyColor, alpha * 0.6F));
        DrawCircleV(point, 1.6F, fade(WHITE, alpha));
    }
}

static void drawPorts(const World& world, const ConnectorView& view, Tile tile, Vector2 center) {
    for (const Dir dir : allDirs) {
        const Structure* other = structureAt(world, neighbor(tile, dir));
        if ((view.links & dirBit(dir)) == 0 || other == nullptr || other->kind == Kind::Path) {
            continue;
        }
        const Vector2 port = edgePoint(center, dir, tilePx / 2.0F - 2.0F);
        drawGlow(port, 9.0F, fade(energyColor, 0.5F * energyOf(view) + 0.1F));
        DrawCircleV(port, 3.0F, fade(mix(energyColor, WHITE, 0.4F), 0.4F + 0.6F * energyOf(view)));
    }
}

void drawConnector(const World& world, Tile tile, const ConnectorView& view, float time) {
    const Vector2 center = toPx(tileCenter(tile));
    const float energy = energyOf(view);
    for (const Dir dir : allDirs) {
        if ((view.links & dirBit(dir)) != 0) {
            drawArm(center, dir, energy);
        }
    }
    drawHub(center, std::popcount(view.links), energy, time);
    drawPulses(view, center, time);
    drawPorts(world, view, tile, center);
}

static Vector2 hopPoint(Vector2 from, Vector2 to, float along) {
    const Vector2 point = lerpPoint(from, to, along);
    return {point.x, point.y - std::sin(along * tau / 2.0F) * 7.0F};
}

void drawBridge(const Link& link, float time) {
    const Vector2 from = toPx(tileCenter(link.from));
    const Vector2 to = toPx(tileCenter(link.to));
    const Vector2 start = lerpPoint(from, to, 0.22F);
    const Vector2 end = lerpPoint(from, to, 0.78F);
    const Color color = elementColor(link.element);
    const float strength = link.open ? 1.0F : 0.35F;
    drawGlow(lerpPoint(from, to, 0.5F), 18.0F, fade(color, 0.45F * strength));
    DrawLineEx(start, end, 8.0F, fade(color, 0.4F * strength));
    DrawLineEx(start, end, 2.5F, fade(mix(color, WHITE, 0.5F), 0.9F * strength));
    DrawCircleV(start, 3.0F, fade(mix(color, WHITE, 0.3F), strength));
    DrawCircleV(end, 3.0F, fade(mix(color, WHITE, 0.3F), strength));
    if (!link.open) {
        return;
    }
    const float seed = static_cast<float>((link.from.col * 7 + link.from.row * 13) % 10) * 0.1F;
    const float shifted = time * 1.3F + seed;
    const float along = shifted - std::floor(shifted);
    drawOrb({link.element, 2}, hopPoint(start, end, along), 0.75F);
}

} // namespace ley
