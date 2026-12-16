#pragma once

#include <array>
#include <map>

#include "core/world.hpp"

namespace ley {

inline constexpr int chunkSize = 32;

struct TerrainCache {
    std::uint64_t seed = 0;
    std::map<Tile, std::array<Terrain, chunkSize * chunkSize>> chunks;
};

Tile chunkOf(Tile tile);
TerrainCache warmTerrain(TerrainCache cache, const World& world, Tile from, Tile to);
Terrain cachedTerrain(const TerrainCache& cache, const World& world, Tile tile);

} // namespace ley
