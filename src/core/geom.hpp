#pragma once

#include <compare>
#include <cstdint>
#include <optional>

namespace ley {

struct Tile {
    int col = 0;
    int row = 0;
    auto operator<=>(const Tile&) const = default;
};

enum class Dir : std::uint8_t { East, South, West, North };

inline constexpr Dir allDirs[] = {Dir::East, Dir::South, Dir::West, Dir::North};

constexpr int dirCol(Dir dir) {
    return dir == Dir::East ? 1 : dir == Dir::West ? -1 : 0;
}

constexpr int dirRow(Dir dir) {
    return dir == Dir::South ? 1 : dir == Dir::North ? -1 : 0;
}

constexpr Tile neighbor(Tile tile, Dir dir) {
    return {tile.col + dirCol(dir), tile.row + dirRow(dir)};
}

constexpr Dir opposite(Dir dir) {
    return static_cast<Dir>((static_cast<int>(dir) + 2) % 4);
}

constexpr Dir rotateCw(Dir dir) {
    return static_cast<Dir>((static_cast<int>(dir) + 1) % 4);
}

constexpr Dir rotateCcw(Dir dir) {
    return static_cast<Dir>((static_cast<int>(dir) + 3) % 4);
}

struct Vec {
    float px = 0;
    float py = 0;
};

constexpr Vec tileCenter(Tile tile) {
    return {static_cast<float>(tile.col) + 0.5F, static_cast<float>(tile.row) + 0.5F};
}

Tile tileAt(Vec pos);

constexpr Tile ringTile(Tile origin, int radius, int index) {
    if (radius == 0) {
        return origin;
    }
    const int side = index / (2 * radius);
    const int offset = index % (2 * radius);
    constexpr int cols[] = {-1, 1, 1, -1};
    constexpr int rows[] = {-1, -1, 1, 1};
    constexpr int stepCols[] = {1, 0, -1, 0};
    constexpr int stepRows[] = {0, 1, 0, -1};
    return {origin.col + cols[side] * radius + stepCols[side] * offset,
            origin.row + rows[side] * radius + stepRows[side] * offset};
}

template <typename Predicate>
constexpr std::optional<Tile> searchRings(Tile origin, int maxRadius, Predicate predicate) {
    for (int radius = 0; radius <= maxRadius; ++radius) {
        const int count = radius == 0 ? 1 : 8 * radius;
        for (int i = 0; i < count; ++i) {
            const Tile tile = ringTile(origin, radius, i);
            if (predicate(tile)) {
                return tile;
            }
        }
    }
    return std::nullopt;
}

float distance(Vec from, Vec to);
Vec moveToward(Vec from, Vec to, float step);

} // namespace ley
