#include "render/scene.hpp"

#include <algorithm>
#include <cmath>
#include <vector>

#include "core/random.hpp"
#include "render/palette.hpp"

namespace ley {

static constexpr Color voidColor{3, 3, 10, 255};
static constexpr Color groundDark{19, 18, 38, 255};
static constexpr Color groundLit{50, 44, 96, 255};
static constexpr Color islandEdge{122, 92, 255, 255};
static constexpr Color pathColor{44, 42, 84, 255};
static constexpr Color shadowRed{255, 59, 92, 255};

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

static void drawPath(const Structure& structure, Vector2 center) {
    const bool horizontal = structure.dir == Dir::East || structure.dir == Dir::West;
    const Rectangle strip = horizontal ? Rectangle{center.x - tilePx / 2, center.y - 7, tilePx, 14}
                                       : Rectangle{center.x - 7, center.y - tilePx / 2, 14, tilePx};
    DrawRectangleRec(strip, pathColor);
    DrawRectangleLinesEx(strip, 1.0F, Color{70, 66, 130, 255});
    drawArrow(center, structure.dir, 5.0F, Color{110, 106, 180, 255});
}

static void drawGlyph(const World& world, const Structure& structure, Vector2 center) {
    const Recipe& recipe = world.recipes[static_cast<std::size_t>(structure.slot)];
    const Color tint = elementColor(structure.tint);
    const bool busy = structure.timer > 0;
    if (busy) {
        drawGlow(center, 28.0F, fade(tint, 0.35F));
    }
    DrawRectangleRounded({center.x - 13, center.y - 13, 26, 26}, 0.3F, 6, {21, 21, 42, 255});
    DrawRectangleRoundedLinesEx({center.x - 13, center.y - 13, 26, 26}, 0.3F, 6, 2.0F, tint);
    for (int i = 0; i < recipeCells; ++i) {
        const Rune rune = recipe[static_cast<std::size_t>(i)];
        if (rune != Rune::None) {
            DrawCircleV({center.x + static_cast<float>(i % 3 - 1) * 7.0F,
                         center.y + static_cast<float>(i / 3 - 1) * 7.0F},
                        2.4F, runeColor(rune));
        }
    }
}

static void drawTower(const Structure& structure, Vector2 center, float time) {
    const Color tint = elementColor(structure.tint);
    const float charge = std::min(1.0F, static_cast<float>(structure.inputs.size()) / 3.0F);
    drawGlow(center, 22.0F + charge * 14.0F, fade(tint, 0.2F + charge * 0.3F));
    DrawCircleV(center, 13.0F, {16, 16, 36, 255});
    DrawRing(center, 12.0F, 14.0F, 0, 360, 24, tint);
    const float bob = std::sin(time * 3.0F) * 1.5F;
    DrawTriangle({center.x, center.y - 10 + bob}, {center.x - 6, center.y + bob},
                 {center.x + 6, center.y + bob}, tint);
    DrawTriangle({center.x - 6, center.y + bob}, {center.x, center.y + 10 + bob},
                 {center.x + 6, center.y + bob}, mix(tint, BLACK, 0.3F));
}

static void drawBeacon(const Structure& structure, Vector2 center, float time) {
    const float radius = beaconRadius(structure.energy);
    const Color gold{255, 226, 150, 255};
    drawGlow(center, radius * tilePx * 0.5F, fade(gold, 0.08F));
    drawGlow(center, 30.0F, fade(gold, 0.5F));
    const float sway = std::sin(time * 1.7F) * 2.0F;
    DrawTriangle({center.x, center.y - 16 + sway}, {center.x - 6, center.y},
                 {center.x + 6, center.y}, gold);
    DrawTriangle({center.x - 6, center.y}, {center.x, center.y + 12}, {center.x + 6, center.y},
                 mix(gold, BLACK, 0.35F));
}

static void drawPortal(const Structure& structure, Vector2 center, float time) {
    const float charge = std::min(1.0F, structure.energy / 48.0F);
    const Color violet{170, 120, 255, 255};
    drawGlow(center, 20.0F + charge * 20.0F, fade(violet, 0.2F + charge * 0.5F));
    DrawRing(center, 10.0F, 14.0F, 0, 360, 32, violet);
    DrawRing(center, 4.0F, 9.0F, time * 200.0F, time * 200.0F + 360.0F * charge, 24,
             fade(elementColor(Element::Air), 0.8F));
    drawArrow({center.x + static_cast<float>(dirCol(structure.dir)) * 12.0F,
               center.y + static_cast<float>(dirRow(structure.dir)) * 12.0F},
              structure.dir, 5.0F, violet);
}

static void drawHealth(const Structure& structure, Vector2 center) {
    const float ratio = structure.hp / structureMaxHp(structure.kind);
    if (ratio >= 0.999F) {
        return;
    }
    DrawRectangleRec({center.x - 12, center.y + 13, 24, 3}, fade(BLACK, 0.7F));
    DrawRectangleRec({center.x - 12, center.y + 13, 24 * ratio, 3}, shadowRed);
}

static void drawStructure(const World& world, Tile tile, const Structure& structure, float time) {
    const Vector2 center = tilePx2(tile);
    switch (structure.kind) {
    case Kind::Path:
        drawPath(structure, center);
        break;
    case Kind::Well:
        drawGlow(center, 30.0F,
                 fade(elementColor(Element::Raw), 0.35F + 0.15F * std::sin(time * 4)));
        drawKindIcon(Kind::Well, center, 13.0F, elementColor(Element::Raw));
        break;
    case Kind::Glyph:
        drawGlyph(world, structure, center);
        break;
    case Kind::Tower:
        drawTower(structure, center, time);
        break;
    case Kind::Beacon:
        drawBeacon(structure, center, time);
        break;
    case Kind::Grower:
        drawKindIcon(Kind::Grower, center, 12.0F, elementColor(Element::Life));
        DrawRing(center, 13.0F, 15.0F, 0, 360.0F * std::min(1.0F, structure.energy / 16.0F), 24,
                 fade(elementColor(Element::Life), 0.7F));
        break;
    case Kind::Portal:
        drawPortal(structure, center, time);
        break;
    }
    drawHealth(structure, center);
}

static bool inRange(const TileRange& range, Tile tile) {
    return tile.col >= range.minCol && tile.col <= range.maxCol && tile.row >= range.minRow &&
           tile.row <= range.maxRow;
}

static void drawOrbs(const World& world, const TileRange& range) {
    for (const MovingOrb& moving : world.orbs) {
        if (!inRange(range, moving.tile)) {
            continue;
        }
        const Structure* path = structureAt(world, moving.tile);
        const Dir dir = path == nullptr ? Dir::East : path->dir;
        const float shift = (std::min(moving.progress, 1.0F) - 0.5F) * tilePx;
        const Vector2 center = tilePx2(moving.tile);
        drawOrb(moving.orb,
                {center.x + static_cast<float>(dirCol(dir)) * shift,
                 center.y + static_cast<float>(dirRow(dir)) * shift},
                1.0F);
    }
}

static void drawCreatures(const World& world, float time) {
    int index = 0;
    for (const Creature& creature : world.creatures) {
        const Vector2 center = toPx(creature.pos);
        const float size = 9.0F + 6.0F * std::sqrt(creature.maxHp / 20.0F);
        const float wobble = time * 5.0F + static_cast<float>(index);
        drawGlow(center, size * 2.2F, fade({120, 40, 140, 255}, 0.35F));
        for (int lobe = 0; lobe < 5; ++lobe) {
            const float angle = static_cast<float>(lobe) * 1.2566F + wobble * 0.3F;
            const float reach =
                size * (0.45F + 0.15F * std::sin(wobble + static_cast<float>(lobe)));
            DrawCircleV({center.x + std::cos(angle) * reach, center.y + std::sin(angle) * reach},
                        size * 0.6F, {4, 4, 10, 255});
        }
        DrawCircleV(center, size * 0.75F, {4, 4, 10, 255});
        DrawCircleV({center.x - size * 0.28F, center.y - size * 0.15F}, 2.2F, shadowRed);
        DrawCircleV({center.x + size * 0.28F, center.y - size * 0.15F}, 2.2F, shadowRed);
        const float ratio = creature.hp / creature.maxHp;
        DrawRing(center, size * 0.95F, size * 1.05F, 0, 360.0F * ratio, 20,
                 fade({180, 60, 200, 255}, 0.6F));
        ++index;
    }
}

static void drawBeams(const World& world) {
    for (const Beam& beam : world.beams) {
        const float alpha = static_cast<float>(beam.ttl) / 12.0F;
        const Color color = elementColor(beam.element);
        DrawLineEx(toPx(beam.from), toPx(beam.to), 7.0F, fade(color, alpha * 0.3F));
        DrawLineEx(toPx(beam.from), toPx(beam.to), 2.5F, fade(color, alpha));
        drawGlow(toPx(beam.to), 14.0F, fade(color, alpha * 0.8F));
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

static void drawGhost(const World& world, const Ghost& ghost) {
    const Vector2 center = tilePx2(ghost.placement.tile);
    const Color tint = ghost.valid ? Color{140, 255, 200, 255} : shadowRed;
    DrawRectangleLinesEx({center.x - tilePx / 2, center.y - tilePx / 2, tilePx, tilePx}, 2.0F,
                         fade(tint, 0.8F));
    if (ghost.placement.kind == Kind::Glyph) {
        Structure preview;
        preview.slot = ghost.placement.slot;
        const std::vector<Orb> outputs =
            previewRecipe(world.recipes[static_cast<std::size_t>(ghost.placement.slot)]);
        preview.tint = outputs.empty() ? Element::Raw : outputs.front().element;
        drawGlyph(world, preview, center);
        return;
    }
    drawKindIcon(ghost.placement.kind, center, 11.0F, fade(tint, 0.7F));
    if (ghost.placement.kind == Kind::Path || ghost.placement.kind == Kind::Portal ||
        ghost.placement.kind == Kind::Grower) {
        drawArrow(center, ghost.placement.dir, 8.0F, tint);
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
    for (const auto& [tile, structure] : world.structures) {
        if (inRange(range, tile)) {
            drawStructure(world, tile, structure, time);
        }
    }
    drawOrbs(world, range);
    drawDarkness(tiles, grid);
    drawCreatures(world, time);
    drawBeams(world);
    drawParticles(particles);
    drawPlayer(world, time);
    if (ghost) {
        drawGhost(world, *ghost);
    }
    EndMode2D();
}

} // namespace ley
