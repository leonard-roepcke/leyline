#include <cmath>

#include "app/app.hpp"

namespace ley {

static Tile nearestLeyline(const World& world) {
    const Tile origin = tileAt(world.player);
    return searchRings(origin, 40,
                       [&world](Tile tile) { return terrainAt(world, tile) == Terrain::Leyline; })
        .value_or(origin);
}

static World put(World world, Tile tile, Kind kind, Dir dir, int slot) {
    Structure structure;
    structure.kind = kind;
    structure.dir = dir;
    structure.slot = slot;
    structure.hp = structureMaxHp(kind);
    world.structures[tile] = structure;
    return world;
}

static World layOut(World world, Tile well) {
    const auto at = [well](int col, int row) { return Tile{well.col + col, well.row + row}; };
    world = put(std::move(world), well, Kind::Well, Dir::East, 0);
    for (int col = 1; col <= 2; ++col) {
        world = put(std::move(world), at(col, 0), Kind::Path, Dir::East, 0);
    }
    world = put(std::move(world), at(3, 0), Kind::Glyph, Dir::East, 1);
    for (int col = 4; col <= 5; ++col) {
        world = put(std::move(world), at(col, 0), Kind::Path, Dir::East, 0);
    }
    world = put(std::move(world), at(6, 0), Kind::Tower, Dir::East, 0);
    for (int row = 1; row <= 2; ++row) {
        world = put(std::move(world), at(3, row), Kind::Path, Dir::South, 0);
    }
    world = put(std::move(world), at(3, 3), Kind::Beacon, Dir::East, 0);
    world.structures.at(at(3, 3)).energy = 120.0F;
    world = put(std::move(world), at(0, -1), Kind::Path, Dir::North, 0);
    world = put(std::move(world), at(0, -2), Kind::Glyph, Dir::North, 2);
    world = put(std::move(world), at(1, -2), Kind::Path, Dir::East, 0);
    world = put(std::move(world), at(2, -2), Kind::Path, Dir::East, 0);
    world = put(std::move(world), at(3, -2), Kind::Tower, Dir::East, 0);
    return world;
}

World demoWorld(std::uint64_t seed) {
    World world = newWorld(seed);
    world.knowledge.runes.fill(true);
    world.knowledge.kinds.fill(true);
    world.recipes[1] = {Rune::Fire, Rune::Amplify, Rune::Split};
    world.recipes[2] = {Rune::Water, Rune::Air};
    const Tile well = nearestLeyline(world);
    for (int row = -4; row <= 5; ++row) {
        for (int col = -2; col <= 8; ++col) {
            const Tile tile{well.col + col, well.row + row};
            if (terrainAt(world, tile) == Terrain::Void) {
                world.terrainEdits[tile] = Terrain::Ground;
            }
        }
    }
    world = layOut(std::move(world), well);
    world.player = tileCenter({well.col + 1, well.row + 2});
    for (int i = 0; i < 4; ++i) {
        const float angle = 0.3F + static_cast<float>(i) * 0.5F;
        world.creatures.push_back({{static_cast<float>(well.col) + 8.0F + std::cos(angle) * 6.0F,
                                    static_cast<float>(well.row) + std::sin(angle) * 6.0F},
                                   40.0F,
                                   40.0F,
                                   0});
    }
    world.tick = firstPulse - 20 * ticksPerSecond;
    return world;
}

} // namespace ley
