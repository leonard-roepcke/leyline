#include "render/terrain_cache.hpp"

namespace ley {

static constexpr std::size_t maxChunks = 2048;

static int floorDiv(int value, int divisor) {
    return value >= 0 ? value / divisor : (value - divisor + 1) / divisor;
}

Tile chunkOf(Tile tile) {
    return {floorDiv(tile.col, chunkSize), floorDiv(tile.row, chunkSize)};
}

static std::array<Terrain, chunkSize * chunkSize> generateChunk(std::uint64_t seed, Tile chunk) {
    std::array<Terrain, chunkSize * chunkSize> cells{};
    for (int row = 0; row < chunkSize; ++row) {
        for (int col = 0; col < chunkSize; ++col) {
            const Tile tile{chunk.col * chunkSize + col, chunk.row * chunkSize + row};
            cells[static_cast<std::size_t>(row * chunkSize + col)] = baseTerrain(seed, tile);
        }
    }
    return cells;
}

TerrainCache warmTerrain(TerrainCache cache, const World& world, Tile from, Tile to) {
    if (cache.seed != world.seed || cache.chunks.size() > maxChunks) {
        cache.chunks.clear();
        cache.seed = world.seed;
    }
    const Tile first = chunkOf(from);
    const Tile last = chunkOf(to);
    for (int row = first.row; row <= last.row; ++row) {
        for (int col = first.col; col <= last.col; ++col) {
            if (!cache.chunks.contains({col, row})) {
                cache.chunks.emplace(Tile{col, row}, generateChunk(world.seed, {col, row}));
            }
        }
    }
    return cache;
}

Terrain cachedTerrain(const TerrainCache& cache, const World& world, Tile tile) {
    const auto edit = world.terrainEdits.find(tile);
    if (edit != world.terrainEdits.end()) {
        return edit->second;
    }
    const Tile chunk = chunkOf(tile);
    const auto found = cache.chunks.find(chunk);
    if (found == cache.chunks.end()) {
        return baseTerrain(world.seed, tile);
    }
    const int col = tile.col - chunk.col * chunkSize;
    const int row = tile.row - chunk.row * chunkSize;
    return found->second[static_cast<std::size_t>(row * chunkSize + col)];
}

} // namespace ley
