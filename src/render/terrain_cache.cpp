#include "render/terrain_cache.hpp"

#include <vector>

namespace ley {

static constexpr std::size_t maxChunks = 2048;
static constexpr int padded = chunkSize + 2;

static int floorDiv(int value, int divisor) {
    return value >= 0 ? value / divisor : (value - divisor + 1) / divisor;
}

Tile chunkOf(Tile tile) {
    return {floorDiv(tile.col, chunkSize), floorDiv(tile.row, chunkSize)};
}

static std::size_t cellIndex(int col, int row, int width) {
    return static_cast<std::size_t>(row) * static_cast<std::size_t>(width) +
           static_cast<std::size_t>(col);
}

static std::vector<Terrain> paddedTerrain(std::uint64_t seed, Tile origin) {
    std::vector<Terrain> cells;
    cells.reserve(static_cast<std::size_t>(padded) * static_cast<std::size_t>(padded));
    for (int row = -1; row <= chunkSize; ++row) {
        for (int col = -1; col <= chunkSize; ++col) {
            cells.push_back(baseTerrain(seed, {origin.col + col, origin.row + row}));
        }
    }
    return cells;
}

static Element partnerOf(std::uint64_t seed, const std::vector<Terrain>& cells, Tile origin,
                         Tile local) {
    const Element own =
        seededLeylineElement(seed, {origin.col + local.col, origin.row + local.row});
    for (int i = 0; i < 9; ++i) {
        const int col = local.col + i % 3 - 1;
        const int row = local.row + i / 3 - 1;
        if (cells[cellIndex(col + 1, row + 1, padded)] != Terrain::Leyline) {
            continue;
        }
        const Element other = seededLeylineElement(seed, {origin.col + col, origin.row + row});
        if (other != own) {
            return other;
        }
    }
    return Element::Raw;
}

static Chunk generateChunk(std::uint64_t seed, Tile chunk) {
    const Tile origin{chunk.col * chunkSize, chunk.row * chunkSize};
    const std::vector<Terrain> cells = paddedTerrain(seed, origin);
    Chunk result;
    for (int row = 0; row < chunkSize; ++row) {
        for (int col = 0; col < chunkSize; ++col) {
            const Terrain terrain = cells[cellIndex(col + 1, row + 1, padded)];
            result.terrain[cellIndex(col, row, chunkSize)] = terrain;
            if (terrain != Terrain::Leyline) {
                continue;
            }
            result.ley[cellIndex(col, row, chunkSize)] = {
                seededLeylineElement(seed, {origin.col + col, origin.row + row}),
                partnerOf(seed, cells, origin, {col, row})};
        }
    }
    return result;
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

static const Chunk* chunkFor(const TerrainCache& cache, const World& world, Tile tile) {
    if (cache.seed != world.seed) {
        return nullptr;
    }
    const auto found = cache.chunks.find(chunkOf(tile));
    return found == cache.chunks.end() ? nullptr : &found->second;
}

static std::size_t localIndex(Tile tile) {
    const Tile chunk = chunkOf(tile);
    return cellIndex(tile.col - chunk.col * chunkSize, tile.row - chunk.row * chunkSize, chunkSize);
}

Terrain cachedTerrain(const TerrainCache& cache, const World& world, Tile tile) {
    const auto edit = world.terrainEdits.find(tile);
    if (edit != world.terrainEdits.end()) {
        return edit->second;
    }
    const Chunk* chunk = chunkFor(cache, world, tile);
    return chunk == nullptr ? baseTerrain(world.seed, tile) : chunk->terrain[localIndex(tile)];
}

LeyCell liveLeyline(const World& world, Tile tile) {
    const std::optional<Element> element = leylineElement(world, tile);
    if (!element) {
        return {};
    }
    return {*element, nodePartner(world, tile).value_or(Element::Raw)};
}

LeyCell cachedLeyline(const TerrainCache& cache, const World& world, Tile tile) {
    const Chunk* chunk = chunkFor(cache, world, tile);
    if (chunk == nullptr || world.terrainEdits.contains(tile)) {
        return liveLeyline(world, tile);
    }
    return chunk->ley[localIndex(tile)];
}

} // namespace ley
