#include "render/scene.hpp"

#include <algorithm>
#include <cmath>
#include <vector>

#include "core/random.hpp"
#include "render/actors.hpp"
#include "render/blueprint.hpp"
#include "render/ghost.hpp"
#include "render/heart.hpp"
#include "render/palette.hpp"
#include "render/structures.hpp"
#include "render/terrain_view.hpp"

namespace ley {

static constexpr Color voidColor{3, 3, 10, 255};
static constexpr Color groundDark{19, 18, 38, 255};
static constexpr Color groundLit{50, 44, 96, 255};
static constexpr Color islandEdge{122, 92, 255, 255};

Vector2 toPx(Vec pos) {
    return {pos.px * tilePx, pos.py * tilePx};
}

static Vector2 tilePx2(Tile tile) {
    return toPx(tileCenter(tile));
}

TileRange visibleTiles(const Camera2D& camera, Vector2 screen) {
    const Vector2 topLeft = GetScreenToWorld2D({0, 0}, camera);
    const Vector2 bottomRight = GetScreenToWorld2D(screen, camera);
    return {static_cast<int>(std::floor(topLeft.x / tilePx)) - 1,
            static_cast<int>(std::floor(bottomRight.x / tilePx)) + 1,
            static_cast<int>(std::floor(topLeft.y / tilePx)) - 1,
            static_cast<int>(std::floor(bottomRight.y / tilePx)) + 1};
}

struct LightGrid {
    TileRange range;
    int width = 0;
    std::vector<float> corners;
};

static LightGrid buildLightGrid(const World& world, const TileRange& range) {
    const std::vector<LightSource> sources = lightSources(world);
    LightGrid grid{range, range.maxCol - range.minCol + 2, {}};
    for (int row = range.minRow; row <= range.maxRow + 1; ++row) {
        for (int col = range.minCol; col <= range.maxCol + 1; ++col) {
            grid.corners.push_back(
                lightFrom(sources, {static_cast<float>(col), static_cast<float>(row)}));
        }
    }
    return grid;
}

static float cornerLight(const LightGrid& grid, int col, int row) {
    const int offset = (row - grid.range.minRow) * grid.width + (col - grid.range.minCol);
    const auto index = static_cast<std::size_t>(offset);
    return grid.corners[index];
}

static void shadeTile(const LightGrid& grid, Tile tile, Color dark, Color lit, float inset) {
    const Rectangle rect{static_cast<float>(tile.col) * tilePx + inset,
                         static_cast<float>(tile.row) * tilePx + inset, tilePx - inset,
                         tilePx - inset};
    const auto shade = [&](int col, int row) {
        return mix(dark, lit, cornerLight(grid, col, row));
    };
    DrawRectangleGradientEx(rect, shade(tile.col, tile.row), shade(tile.col, tile.row + 1),
                            shade(tile.col + 1, tile.row + 1), shade(tile.col + 1, tile.row));
}

static TerrainGrid buildTerrainGrid(const World& world, const TerrainCache& cache,
                                    const TileRange& visible) {
    const TileRange range{visible.minCol - 1, visible.maxCol + 1, visible.minRow - 1,
                          visible.maxRow + 1};
    TerrainGrid grid{range, range.maxCol - range.minCol + 1, {}};
    for (int row = range.minRow; row <= range.maxRow; ++row) {
        for (int col = range.minCol; col <= range.maxCol; ++col) {
            const Terrain terrain = cachedTerrain(cache, world, {col, row});
            grid.cells.push_back(terrain);
            grid.ley.push_back(terrain == Terrain::Leyline ? cachedLeyline(cache, world, {col, row})
                                                           : LeyCell{});
        }
    }
    return grid;
}

static std::vector<TileView> collectTiles(const World& world, const TerrainGrid& terrain,
                                          const TileRange& range) {
    const std::vector<LightSource> sources = lightSources(world);
    std::vector<TileView> tiles;
    for (int row = range.minRow; row <= range.maxRow; ++row) {
        for (int col = range.minCol; col <= range.maxCol; ++col) {
            const Tile tile{col, row};
            tiles.push_back({tile, terrain.at(tile), lightFrom(sources, tileCenter(tile))});
        }
    }
    return tiles;
}

static void drawStars(const World& world, const TileView& view) {
    const float chance = unitHash(world.seed, view.tile.col, view.tile.row, 5);
    if (chance > 0.06F) {
        return;
    }
    const Vector2 corner =
        toPx({static_cast<float>(view.tile.col), static_cast<float>(view.tile.row)});
    const float offsetX = unitHash(world.seed, view.tile.col, view.tile.row, 6) * tilePx;
    const float offsetY = unitHash(world.seed, view.tile.col, view.tile.row, 7) * tilePx;
    DrawCircleV({corner.x + offsetX, corner.y + offsetY}, 0.6F + chance * 10.0F,
                fade(WHITE, 0.15F + chance * 4.0F));
}

static void drawEdges(const TerrainGrid& terrain, const TileView& view, Rectangle rect) {
    const Color edge = fade(islandEdge, 0.25F + view.light * 0.4F);
    for (const Dir dir : allDirs) {
        if (terrain.at(neighbor(view.tile, dir)) != Terrain::Void) {
            continue;
        }
        const float left = dir == Dir::East ? rect.x + rect.width : rect.x;
        const float top = dir == Dir::South ? rect.y + rect.height : rect.y;
        const bool vertical = dir == Dir::East || dir == Dir::West;
        DrawLineEx({left, top},
                   {vertical ? left : left + rect.width, vertical ? top + rect.height : top}, 2.0F,
                   edge);
    }
}

static void drawTerrain(const World& world, const TerrainGrid& terrain,
                        const std::vector<TileView>& tiles, const LightGrid& grid, float time) {
    for (const TileView& view : tiles) {
        if (view.terrain == Terrain::Void) {
            drawStars(world, view);
            continue;
        }
        const Rectangle rect{static_cast<float>(view.tile.col) * tilePx,
                             static_cast<float>(view.tile.row) * tilePx, tilePx, tilePx};
        shadeTile(grid, view.tile, groundDark, groundLit, 1.0F);
        drawEdges(terrain, view, rect);
    }
    drawLeylines(terrain, tiles, time);
}

static void drawRelics(const World& world, const std::vector<TileView>& tiles, float time) {
    for (const TileView& view : tiles) {
        if (view.terrain == Terrain::Void) {
            continue;
        }
        const Relic relic = relicAt(world, view.tile);
        if (relic == Relic::None) {
            continue;
        }
        const Vector2 center = tilePx2(view.tile);
        const Color stone{27, 26, 48, 255};
        DrawRectanglePro({center.x - 10, center.y + 2, 14, 14}, {7, 7}, 12, stone);
        DrawRectanglePro({center.x + 8, center.y + 6, 11, 11}, {5, 5}, -15, stone);
        const float pulse = 0.5F + 0.5F * std::sin(time * 3.0F);
        const Color violet{180, 140, 255, 255};
        drawGlow(center, 26.0F, fade(violet, 0.25F + pulse * 0.25F));
        DrawRing(center, 7.0F, 9.0F, time * 90.0F, time * 90.0F + 270.0F, 20,
                 fade(violet, 0.4F + pulse * 0.6F));
    }
}

static void drawDarkness(const std::vector<TileView>& tiles, const LightGrid& grid) {
    for (const TileView& view : tiles) {
        if (view.terrain != Terrain::Void) {
            shadeTile(grid, view.tile, fade(voidColor, 0.4F), fade(voidColor, 0.0F), 0.0F);
        }
    }
}

static bool inRange(const TileRange& range, Tile tile) {
    return tile.col >= range.minCol && tile.col <= range.maxCol && tile.row >= range.minRow &&
           tile.row <= range.maxRow;
}

static void drawConnectors(const World& world, const FlowTopology& topology, const TileRange& range,
                           float time) {
    const FlowRoutes routes = flowRoutes(world, topology);
    for (std::size_t i = 0; i < topology.tiles.size(); ++i) {
        if (inRange(range, topology.tiles[i])) {
            const ConnectorView view{routes.links[i], routes.exits[i], routes.spill[i]};
            drawConnector(world, topology.tiles[i], view, time);
        }
    }
}

static void drawBridges(const World& world, const FlowTopology& topology, const TileRange& range,
                        float time) {
    for (const Link& link : activeLinks(world, topology)) {
        const bool direct = world.structures.at(link.from).kind != Kind::Path &&
                            world.structures.at(link.to).kind != Kind::Path;
        if (direct && inRange(range, link.from)) {
            drawBridge(link, time);
        }
    }
}

static void drawStructures(const World& world, const TileRange& range, float time) {
    const auto topology = flowTopology(world);
    drawConnectors(world, *topology, range, time);
    drawOrbs(world, range);
    for (const auto& [tile, structure] : world.structures) {
        if (structure.kind != Kind::Path && structure.kind != Kind::Heart && inRange(range, tile)) {
            drawStructure(world, tile, structure, time);
        }
    }
    const std::optional<Tile> heart = heartTile(world);
    if (heart && inRange(range, *heart)) {
        drawStructure(world, *heart, world.structures.at(*heart), time);
    }
    drawBridges(world, *topology, range, time);
}

static void drawRanges(const World& world, const TileRange& range, float time) {
    if (world.creatures.empty()) {
        return;
    }
    for (const auto& [tile, structure] : world.structures) {
        if (structure.kind == Kind::Tower && inRange(range, tile)) {
            drawTowerRange(world, tile, structure, time);
        }
    }
}

void drawScene(const World& world, const TerrainCache& cache, const Camera2D& camera,
               Vector2 screen, float time, const std::optional<Ghost>& ghost,
               const Particles& particles, const Flourishes& fx) {
    ClearBackground(voidColor);
    const TileRange range = visibleTiles(camera, screen);
    const TerrainGrid terrain = buildTerrainGrid(world, cache, range);
    const std::vector<TileView> tiles = collectTiles(world, terrain, range);
    const LightGrid grid = buildLightGrid(world, range);
    BeginMode2D(camera);
    drawTerrain(world, terrain, tiles, grid, time);
    drawHeartAura(world, time);
    drawRelics(world, tiles, time);
    drawBlueprint(world, time);
    drawStructures(world, range, time);
    if (!heartTile(world)) {
        drawHeartGhost(world, time);
    }
    drawVitality(world, range, time);
    drawDarkness(tiles, grid);
    drawRanges(world, range, time);
    drawCreatures(world, time);
    drawBeams(world);
    drawParticles(particles);
    drawFlourishes(fx);
    drawMage(world, time);
    if (ghost) {
        drawGhost(*ghost, time);
    }
    EndMode2D();
}

} // namespace ley
