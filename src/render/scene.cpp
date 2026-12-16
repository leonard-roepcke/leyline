#include "render/scene.hpp"

#include <algorithm>
#include <cmath>
#include <vector>

#include "core/random.hpp"
#include "render/actors.hpp"
#include "render/ghost.hpp"
#include "render/palette.hpp"
#include "render/structures.hpp"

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

struct TileView {
    Tile tile;
    Terrain terrain;
    float light;
};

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

struct TerrainGrid {
    TileRange range;
    int width = 0;
    std::vector<Terrain> cells;

    [[nodiscard]] Terrain at(Tile tile) const {
        if (tile.col < range.minCol || tile.col > range.maxCol || tile.row < range.minRow ||
            tile.row > range.maxRow) {
            return Terrain::Void;
        }
        const int offset = (tile.row - range.minRow) * width + (tile.col - range.minCol);
        return cells[static_cast<std::size_t>(offset)];
    }
};

static TerrainGrid buildTerrainGrid(const World& world, const TerrainCache& cache,
                                    const TileRange& visible) {
    const TileRange range{visible.minCol - 1, visible.maxCol + 1, visible.minRow - 1,
                          visible.maxRow + 1};
    TerrainGrid grid{range, range.maxCol - range.minCol + 1, {}};
    for (int row = range.minRow; row <= range.maxRow; ++row) {
        for (int col = range.minCol; col <= range.maxCol; ++col) {
            grid.cells.push_back(cachedTerrain(cache, world, {col, row}));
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

static void drawLeyline(const TerrainGrid& terrain, const TileView& view, float time) {
    const Vector2 center = tilePx2(view.tile);
    const float pulse =
        0.45F + 0.25F * std::sin(time * 2.0F + static_cast<float>(view.tile.col) * 0.3F);
    const Color cyan = fade(elementColor(Element::Raw), pulse);
    for (const Dir dir : {Dir::East, Dir::South}) {
        const Tile next = neighbor(view.tile, dir);
        if (terrain.at(next) == Terrain::Leyline) {
            DrawLineEx(center, tilePx2(next), 3.0F, cyan);
        }
    }
    const auto isLey = [&terrain](Tile tile) { return terrain.at(tile) == Terrain::Leyline; };
    const Tile east = neighbor(view.tile, Dir::East);
    for (const Dir side : {Dir::South, Dir::North}) {
        const Tile diagonal = neighbor(east, side);
        if (isLey(diagonal) && !isLey(east) && !isLey(neighbor(view.tile, side))) {
            DrawLineEx(center, tilePx2(diagonal), 3.0F, cyan);
        }
    }
    DrawCircleV(center, 3.0F, cyan);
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
    for (const TileView& view : tiles) {
        if (view.terrain == Terrain::Leyline) {
            drawLeyline(terrain, view, time);
        }
    }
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

static void drawPlayer(const World& world, float time) {
    const Vector2 center = toPx(world.player);
    const float bob = std::sin(time * 4.0F) * 1.5F;
    drawGlow(center, 60.0F, fade(WHITE, 0.12F));
    drawGlow(center, 18.0F, fade({200, 200, 255, 255}, 0.6F));
    DrawTriangle({center.x, center.y - 6 + bob}, {center.x - 7, center.y + 10 + bob},
                 {center.x + 7, center.y + 10 + bob}, {232, 230, 255, 255});
    DrawCircleV({center.x, center.y - 9 + bob}, 5.0F, WHITE);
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

static void drawStructures(const World& world, const TileRange& range, float time) {
    for (const auto& [tile, structure] : world.structures) {
        if (structure.kind == Kind::Path && inRange(range, tile)) {
            drawBelt(world, tile, structure, time);
        }
    }
    drawOrbs(world, range);
    for (const auto& [tile, structure] : world.structures) {
        if (structure.kind != Kind::Path && inRange(range, tile)) {
            drawStructure(world, tile, structure, time);
        }
    }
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
               const Particles& particles) {
    ClearBackground(voidColor);
    const TileRange range = visibleTiles(camera, screen);
    const TerrainGrid terrain = buildTerrainGrid(world, cache, range);
    const std::vector<TileView> tiles = collectTiles(world, terrain, range);
    const LightGrid grid = buildLightGrid(world, range);
    BeginMode2D(camera);
    drawTerrain(world, terrain, tiles, grid, time);
    drawRelics(world, tiles, time);
    drawStructures(world, range, time);
    drawDarkness(tiles, grid);
    drawRanges(world, range, time);
    drawCreatures(world, time);
    drawBeams(world);
    drawParticles(particles);
    drawPlayer(world, time);
    if (ghost) {
        drawGhost(world, *ghost, time);
    }
    EndMode2D();
}

} // namespace ley
