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

static LineStyle styleOf(Element element) {
    switch (element) {
    case Element::Earth:
        return {5.0F, 0.9F, 0.35F, 0.55F};
    case Element::Air:
        return {1.8F, 5.5F, 0.9F, 0.45F};
    case Element::Water:
        return {3.2F, 2.2F, 0.6F, 0.45F};
    default:
        return {3.0F, 3.0F, 0.5F, 0.4F};
    }
}

static float wave(Element element, Tile tile, float time) {
    const LineStyle style = styleOf(element);
    const float along = static_cast<float>(tile.col + tile.row) * style.spacing;
    const float base = 0.5F + 0.5F * std::sin(time * style.speed - along);
    if (element != Element::Fire) {
        return style.floor + (1.0F - style.floor) * base;
    }
    const float flicker = std::sin(time * 17.0F + static_cast<float>(tile.col * 7 + tile.row * 13));
    return style.floor + (1.0F - style.floor) * (0.6F * base + 0.4F * (0.5F + 0.5F * flicker));
}

static Color lineColor(Element element, Tile tile, float time) {
    const Color color = elementColor(element);
    const Color tone = element == Element::Earth ? mix(color, BLACK, 0.15F) : color;
    return fade(tone, wave(element, tile, time));
}

static void drawLink(const TerrainGrid& terrain, Tile from, Tile into, float time) {
    const LeyCell own = terrain.leyAt(from);
    const LeyCell other = terrain.leyAt(into);
    const Vector2 start = toPx(tileCenter(from));
    const Vector2 end = toPx(tileCenter(into));
    if (own.element == other.element) {
        DrawLineEx(start, end, styleOf(own.element).width, lineColor(own.element, from, time));
        return;
    }
    const Vector2 middle{(start.x + end.x) / 2.0F, (start.y + end.y) / 2.0F};
    DrawLineEx(start, middle, styleOf(own.element).width, lineColor(own.element, from, time));
    DrawLineEx(middle, end, styleOf(other.element).width, lineColor(other.element, into, time));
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

static Vector2 flowTarget(const TerrainGrid& terrain, Tile tile) {
    for (const Dir dir : {Dir::East, Dir::South, Dir::North, Dir::West}) {
        if (terrain.at(neighbor(tile, dir)) == Terrain::Leyline) {
            return toPx(tileCenter(neighbor(tile, dir)));
        }
    }
    return toPx(tileCenter(tile));
}

static void drawEmber(Vector2 center, float seed, float time, Color color) {
    const float phase = phaseOf(time * 0.8F + seed);
    const Vector2 spark{center.x + std::sin(phase * 9.0F + seed * 6.0F) * 3.5F,
                        center.y - 2.0F - phase * 16.0F};
    const Color hot = mix(color, Color{255, 230, 120, 255}, phase);
    DrawCircleV(spark, 1.9F * (1.0F - phase) + 0.4F, fade(hot, 0.9F * (1.0F - phase)));
}

static void drawRipple(Vector2 center, float seed, float time, Color color) {
    const float phase = phaseOf(time * 0.45F + seed);
    const float radius = 2.5F + phase * 10.0F;
    DrawRing(center, radius - 0.7F, radius + 0.7F, 0, 360, 18, fade(color, 0.55F * (1.0F - phase)));
}

static void drawStone(Vector2 center, Tile tile, float time, Color color) {
    const float pulse = wave(Element::Earth, tile, time);
    DrawPoly(center, 4, 3.0F + pulse * 2.5F, 45.0F,
             fade(mix(color, WHITE, 0.15F), 0.5F + pulse * 0.5F));
}

static void drawStreak(Vector2 center, Vector2 target, float seed, float time, Color color) {
    const float phase = phaseOf(time * 2.6F + seed);
    const auto along = [&](float amount) {
        return Vector2{center.x + (target.x - center.x) * amount,
                       center.y + (target.y - center.y) * amount};
    };
    const float head = phase * 1.4F - 0.2F;
    DrawLineEx(along(std::max(0.0F, head - 0.45F)), along(std::clamp(head, 0.0F, 1.0F)), 1.4F,
               fade(mix(color, WHITE, 0.5F), 0.85F * std::sin(phase * tau / 2.0F)));
}

static void drawMote(const TerrainGrid& terrain, Tile tile, Element element, float time) {
    const Vector2 center = toPx(tileCenter(tile));
    const Color color = elementColor(element);
    const float seed = unitHash(7, tile.col, tile.row, 3);
    switch (element) {
    case Element::Fire:
        drawEmber(center, seed, time, color);
        break;
    case Element::Water:
        drawRipple(center, seed, time, color);
        break;
    case Element::Earth:
        drawStone(center, tile, time, color);
        break;
    default:
        drawStreak(center, flowTarget(terrain, tile), seed, time, color);
        break;
    }
}

static void drawNode(Tile tile, const LeyCell& cell, float time) {
    const Vector2 center = toPx(tileCenter(tile));
    const Color own = elementColor(cell.element);
    const Color partner = elementColor(cell.partner);
    const Color blend = mix(own, partner, 0.5F);
    const float spin = time * 0.5F;
    const float pulse = 0.5F + 0.5F * std::sin(time * 2.4F);
    drawGlow(center, 32.0F + pulse * 8.0F, fade(blend, 0.45F));
    DrawCircleV(center, 12.0F, Color{10, 9, 22, 200});
    DrawPolyLinesEx(center, 4, 15.0F, spin * 57.3F, 2.4F, own);
    DrawPolyLinesEx(center, 4, 15.0F, -spin * 57.3F + 45.0F, 2.4F, partner);
    DrawRing(center, 8.5F, 10.0F, 0, 360, 24, fade(blend, 0.7F));
    drawStar(center, 4, 8.0F + pulse * 2.0F, 2.2F, spin * 2.0F, mix(blend, WHITE, 0.6F));
    DrawCircleV(center, 2.4F, WHITE);
}

void drawLeylines(const TerrainGrid& terrain, const std::vector<TileView>& tiles, float time) {
    for (const TileView& view : tiles) {
        if (view.terrain == Terrain::Leyline) {
            drawLinks(terrain, view.tile, time);
        }
    }
    for (const TileView& view : tiles) {
        if (view.terrain != Terrain::Leyline) {
            continue;
        }
        const LeyCell cell = terrain.leyAt(view.tile);
        if (cell.partner != Element::Raw) {
            drawNode(view.tile, cell, time);
            continue;
        }
        drawMote(terrain, view.tile, cell.element, time);
    }
}

} // namespace ley
