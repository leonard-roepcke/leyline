#include "core/walls.hpp"

#include <cmath>

namespace ley {

bool isWall(const World& world, Tile tile) {
    const Structure* structure = structureAt(world, tile);
    return structure != nullptr && structure->kind == Kind::Wall;
}

std::optional<Tile> wallBetween(const World& world, Vec from, Vec to) {
    const Tile start = tileAt(from);
    const Tile end = tileAt(to);
    if (start == end) {
        return std::nullopt;
    }
    for (const Tile tile : {end, Tile{end.col, start.row}, Tile{start.col, end.row}}) {
        if (tile != start && isWall(world, tile)) {
            return tile;
        }
    }
    return std::nullopt;
}

WallStep stepPastWalls(const World& world, Vec from, Vec to) {
    const std::optional<Tile> wall = wallBetween(world, from, to);
    if (!wall) {
        return {to, std::nullopt};
    }
    const bool alongCol = std::abs(to.px - from.px) >= std::abs(to.py - from.py);
    const Vec slide = alongCol ? Vec{to.px, from.py} : Vec{from.px, to.py};
    if (!wallBetween(world, from, slide)) {
        return {slide, std::nullopt};
    }
    return {from, wall};
}

World biteWall(World world, Tile tile, float damage) {
    Structure& wall = world.structures.at(tile);
    const bool firstBite = wall.timer < wallFlashTicks;
    const bool chip = firstBite && (wall.timer == 0 || world.tick % wallChipPeriod == 0);
    wall.hp -= damage;
    wall.timer = wallFlashTicks;
    if (chip) {
        world.events.push_back({EventKind::Chipped, tileCenter(tile), Element::Earth});
    }
    return world;
}

World coolWalls(World world) {
    for (auto& [tile, structure] : world.structures) {
        if (structure.kind == Kind::Wall && structure.timer > 0) {
            structure.timer -= 1;
        }
    }
    return world;
}

} // namespace ley
