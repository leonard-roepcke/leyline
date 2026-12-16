#pragma once

#include <array>
#include <map>

#include "core/world.hpp"

namespace ley {

inline constexpr int chunkSize = 32;
inline constexpr int chunkCells = chunkSize * chunkSize;

struct LeyCell {
    Element element = Element::Raw;
    Element partner = Element::Raw;
    bool operator==(const LeyCell&) const = default;
};

struct Chunk {
    std::array<Terrain, chunkCells> terrain{};
    std::array<LeyCell, chunkCells> ley{};
};

struct TerrainCache {
    std::uint64_t seed = 0;
    std::map<Tile, Chunk> chunks;
};

Tile chunkOf(Tile tile);
TerrainCache warmTerrain(TerrainCache cache, const World& world, Tile from, Tile to);
Terrain cachedTerrain(const TerrainCache& cache, const World& world, Tile tile);
LeyCell cachedLeyline(const TerrainCache& cache, const World& world, Tile tile);
LeyCell liveLeyline(const World& world, Tile tile);

} // namespace ley
