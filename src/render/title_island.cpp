#include <cmath>

#include "render/palette.hpp"
#include "render/shapes.hpp"
#include "render/title_parts.hpp"

namespace ley {

float hashed(int index, int salt) {
    const float value =
        std::sin(static_cast<float>(index) * 12.9898F + static_cast<float>(salt) * 78.233F) *
        43758.5453F;
    return value - std::floor(value);
}

float cycle(float value) {
    return value - std::floor(value);
}

void drawDot(Vector2 center, float radius, Color color) {
    DrawPoly(center, 8, radius, 0.0F, color);
}

std::vector<Vector2> islandRim(const IslandShape& shape) {
    constexpr int points = 64;
    const auto seed = static_cast<float>(shape.seed);
    std::vector<Vector2> rim;
    for (int i = 0; i < points; ++i) {
        const float angle = static_cast<float>(i) * tau / points;
        const float wobble = 1.0F + 0.07F * std::sin(3.0F * angle + seed) +
                             0.04F * std::sin(7.0F * angle + seed * 2.0F) +
                             0.02F * std::sin(13.0F * angle + seed * 3.0F);
        rim.push_back({shape.center.x + std::cos(angle) * shape.radiusX * wobble,
                       shape.center.y + std::sin(angle) * shape.radiusY * wobble});
    }
    return rim;
}

Vector2 onSurface(const IslandShape& shape, float across, float along) {
    return {shape.center.x + across * shape.radiusX, shape.center.y + along * shape.radiusY};
}

static void fillFan(Vector2 center, const std::vector<Vector2>& rim, Color color) {
    for (std::size_t i = 0; i < rim.size(); ++i) {
        drawTriangleAny(center, rim[i], rim[(i + 1) % rim.size()], color);
    }
}

static void drawFrontEdge(const std::vector<Vector2>& rim, Vector2 center, float thick,
                          Color color) {
    for (std::size_t i = 0; i < rim.size(); ++i) {
        const Vector2 from = rim[i];
        const Vector2 to = rim[(i + 1) % rim.size()];
        if (from.y >= center.y - 2.0F && to.y >= center.y - 2.0F) {
            DrawLineEx(from, to, thick, color);
        }
    }
}

static IslandShape layerShape(const IslandShape& shape, int layer, int layers) {
    const float fraction = static_cast<float>(layer) / static_cast<float>(layers);
    const float taper = std::pow(1.0F - fraction, 1.25F);
    const float drift = (hashed(layer, shape.seed) - 0.5F) * shape.radiusX * 0.18F * fraction;
    return {{shape.center.x + drift, shape.center.y + shape.depth * std::pow(fraction, 0.9F)},
            shape.radiusX * (0.12F + 0.88F * taper),
            shape.radiusY * (0.12F + 0.88F * taper),
            0.0F,
            shape.seed + layer * 7};
}

static void drawStalactites(const IslandShape& layer, Color rock, int salt) {
    for (int i = 0; i < 7; ++i) {
        const float across = -0.85F + static_cast<float>(i) * 0.28F + hashed(i, salt) * 0.1F;
        const float along = std::sqrt(std::max(0.0F, 1.0F - across * across)) * 0.92F;
        const Vector2 base = onSurface(layer, across, along);
        const float length = layer.radiusY * (0.5F + hashed(i, salt + 1) * 1.1F);
        drawSpike(base, tau / 4.0F, length, layer.radiusX * 0.09F, rock);
    }
}

void drawIslandBody(const IslandShape& shape, Color rock, Color rim, float time) {
    constexpr int layers = 9;
    for (int layer = layers; layer >= 1; --layer) {
        const IslandShape slice = layerShape(shape, layer, layers);
        const float depth = static_cast<float>(layer) / layers;
        const Color shade = mix(rock, BLACK, depth * 0.75F);
        drawStalactites(slice, shade, shape.seed + layer);
        const std::vector<Vector2> outline = islandRim(slice);
        fillFan(slice.center, outline, shade);
        const float shimmer = 0.5F + 0.5F * std::sin(time * 1.3F + static_cast<float>(layer));
        drawFrontEdge(outline, slice.center, 1.5F,
                      fade(rim, (0.08F + 0.1F * shimmer) * (1.0F - depth)));
    }
}

void drawIslandTop(const IslandShape& shape, Color ground, Color rim) {
    const std::vector<Vector2> outline = islandRim(shape);
    const IslandShape lip{{shape.center.x, shape.center.y + shape.radiusY * 0.12F},
                          shape.radiusX,
                          shape.radiusY,
                          0.0F,
                          shape.seed};
    fillFan(lip.center, islandRim(lip), mix(ground, BLACK, 0.45F));
    fillFan(shape.center, outline, ground);
    drawFrontEdge(islandRim(lip), lip.center, 2.0F, fade(rim, 0.45F));
    for (std::size_t i = 0; i < outline.size(); ++i) {
        DrawLineEx(outline[i], outline[(i + 1) % outline.size()], 2.5F, fade(rim, 0.85F));
    }
}

} // namespace ley
