#pragma once

#include <optional>

#include "core/world.hpp"

namespace ley {

inline constexpr int wallFlashTicks = 14;
inline constexpr int wallChipPeriod = 12;

struct WallStep {
    Vec pos;
    std::optional<Tile> wall;
};

bool isWall(const World& world, Tile tile);
std::optional<Tile> wallBetween(const World& world, Vec from, Vec to);
WallStep stepPastWalls(const World& world, Vec from, Vec to);
World biteWall(World world, Tile tile, float damage);
World coolWalls(World world);

} // namespace ley
