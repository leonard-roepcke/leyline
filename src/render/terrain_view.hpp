#pragma once

#include <vector>

#include "core/world.hpp"
#include "render/scene.hpp"
#include "render/terrain_cache.hpp"

namespace ley {

struct TileView {
    Tile tile;
    Terrain terrain;
    float light;
};

struct TerrainGrid {
    TileRange range;
    int width = 0;
    std::vector<Terrain> cells;
    std::vector<LeyCell> ley;

    [[nodiscard]] bool contains(Tile tile) const {
        return tile.col >= range.minCol && tile.col <= range.maxCol && tile.row >= range.minRow &&
               tile.row <= range.maxRow;
    }

    [[nodiscard]] std::size_t index(Tile tile) const {
        return static_cast<std::size_t>(tile.row - range.minRow) * static_cast<std::size_t>(width) +
               static_cast<std::size_t>(tile.col - range.minCol);
    }

    [[nodiscard]] Terrain at(Tile tile) const {
        return contains(tile) ? cells[index(tile)] : Terrain::Void;
    }

    [[nodiscard]] LeyCell leyAt(Tile tile) const {
        return contains(tile) ? ley[index(tile)] : LeyCell{};
    }
};

void drawLeylines(const TerrainGrid& terrain, const std::vector<TileView>& tiles, float time);

} // namespace ley
