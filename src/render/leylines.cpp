#include <algorithm>
#include <cmath>

#include "core/random.hpp"
#include "render/palette.hpp"
#include "render/shapes.hpp"
#include "render/terrain_view.hpp"

namespace ley {

struct LineStyle {
    float width;
    float speed;
    float spacing;
    float floor;
};

static LineStyle styleOf(LeylineTier tier) {
    switch (tier) {
    case LeylineTier::Red:
        return {4.2F, 4.5F, 0.7F, 0.35F};
    case LeylineTier::Gold:
        return {4.6F, 2.0F, 0.4F, 0.6F};
    default:
        return {3.0F, 1.2F, 0.35F, 0.5F};
    }
}

static float wave(LeylineTier tier, Tile tile, float time) {
    const LineStyle style = styleOf(tier);
    const float along = static_cast<float>(tile.col + tile.row) * style.spacing;
    const float base = 0.5F + 0.5F * std::sin(time * style.speed - along);
    if (tier == LeylineTier::Red) {
        const float throb = std::pow(base, 3.0F);
        return style.floor + (1.0F - style.floor) * throb;
    }
    if (tier == LeylineTier::Gold) {
        const float shimmer =
            std::sin(time * 11.0F + static_cast<float>(tile.col * 7 + tile.row * 13));
        return style.floor + (1.0F - style.floor) * (0.6F * base + 0.4F * (0.5F + 0.5F * shimmer));
    }
    return style.floor + (1.0F - style.floor) * base;
}

static Color lineColor(LeylineTier tier, Tile tile, float time) {
    const Color color = tierColor(tier);
    const float strength = wave(tier, tile, time);
    const Color hot = tier == LeylineTier::Blue ? color : mix(color, WHITE, strength * 0.35F);
    return fade(hot, strength);
}

static void drawSegment(Vector2 start, Vector2 end, LeylineTier tier, Tile tile, float time) {
    const LineStyle style = styleOf(tier);
    if (tier != LeylineTier::Blue) {
        DrawLineEx(start, end, style.width * 2.6F,
                   fade(tierColor(tier), 0.12F + 0.12F * wave(tier, tile, time)));
    }
    DrawLineEx(start, end, style.width, lineColor(tier, tile, time));
}

static void drawLink(const TerrainGrid& terrain, Tile from, Tile into, float time) {
    const LeylineTier own = terrain.leyAt(from).tier;
    const LeylineTier other = terrain.leyAt(into).tier;
    const Vector2 start = toPx(tileCenter(from));
    const Vector2 end = toPx(tileCenter(into));
    if (own == other) {
        drawSegment(start, end, own, from, time);
        return;
    }
    const Vector2 middle{(start.x + end.x) / 2.0F, (start.y + end.y) / 2.0F};
    drawSegment(start, middle, own, from, time);
    drawSegment(middle, end, other, into, time);
}

static void drawLinks(const TerrainGrid& terrain, Tile tile, float time) {
    const auto isLey = [&terrain](Tile other) { return terrain.at(other) == Terrain::Leyline; };
    for (const Dir dir : {Dir::East, Dir::South}) {
        if (isLey(neighbor(tile, dir))) {
            drawLink(terrain, tile, neighbor(tile, dir), time);
        }
    }
    const Tile east = neighbor(tile, Dir::East);
    for (const Dir side : {Dir::South, Dir::North}) {
        const Tile diagonal = neighbor(east, side);
        if (isLey(diagonal) && !isLey(east) && !isLey(neighbor(tile, side))) {
            drawLink(terrain, tile, diagonal, time);
        }
    }
}

static float phaseOf(float value) {
    return value - std::floor(value);
}

static void drawCalmRipple(Vector2 center, float seed, float time, Color color) {
    const float phase = phaseOf(time * 0.3F + seed);
    const float radius = 2.5F + phase * 9.0F;
    DrawRing(center, radius - 0.6F, radius + 0.6F, 0, 360, 18, fade(color, 0.4F * (1.0F - phase)));
}

static void drawEmber(Vector2 center, float seed, float time, Color color) {
    for (int i = 0; i < 2; ++i) {
        const float phase = phaseOf(time * 0.9F + seed + static_cast<float>(i) * 0.5F);
        const Vector2 spark{center.x + std::sin(phase * 9.0F + seed * 6.0F) * 4.0F,
                            center.y - 2.0F - phase * 18.0F};
        const Color hot = mix(color, Color{255, 200, 120, 255}, phase);
        DrawCircleV(spark, 2.0F * (1.0F - phase) + 0.4F, fade(hot, 0.9F * (1.0F - phase)));
    }
}

static void drawSparkle(Vector2 center, float seed, float time, Color color) {
    const float phase = phaseOf(time * 0.7F + seed);
    const float twinkle = std::sin(phase * tau / 2.0F);
    const Vector2 spot{center.x + (seed - 0.5F) * 18.0F,
                       center.y +
                           (unitHash(3, static_cast<int>(seed * 97.0F), 1, 1) - 0.5F) * 18.0F};
    drawGlow(center, 14.0F, fade(color, 0.18F));
    drawStar(spot, 4, 2.0F + twinkle * 4.5F, 0.8F, phase, fade(mix(color, WHITE, 0.6F), twinkle));
}

static void drawMote(Tile tile, LeylineTier tier, float time) {
    const Vector2 center = toPx(tileCenter(tile));
    const Color color = tierColor(tier);
    const float seed = unitHash(7, tile.col, tile.row, 3);
    switch (tier) {
    case LeylineTier::Red:
        drawEmber(center, seed, time, color);
        break;
    case LeylineTier::Gold:
        drawSparkle(center, seed, time, color);
        break;
    default:
        if (seed < 0.5F) {
            drawCalmRipple(center, seed, time, color);
        }
        break;
    }
}

void drawLeylines(const TerrainGrid& terrain, const std::vector<TileView>& tiles, float time) {
    for (const TileView& view : tiles) {
        if (view.terrain == Terrain::Leyline) {
            drawLinks(terrain, view.tile, time);
        }
    }
    for (const TileView& view : tiles) {
        if (view.terrain == Terrain::Leyline) {
            drawMote(view.tile, terrain.leyAt(view.tile).tier, time);
        }
    }
}

} // namespace ley
