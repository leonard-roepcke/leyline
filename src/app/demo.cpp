#include <algorithm>
#include <cmath>
#include <optional>
#include <vector>

#include "app/app.hpp"

namespace ley {

static Tile nearestBlueLeyline(const World& world) {
    const Tile origin = tileAt(world.player);
    return searchRings(origin, 40,
                       [&world](Tile tile) {
                           return terrainAt(world, tile) == Terrain::Leyline &&
                                  leylineTier(world, tile) == LeylineTier::Blue;
                       })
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

struct DemoPiece {
    int col;
    int row;
    Kind kind;
    Element element = Element::Raw;
};

static constexpr DemoPiece demoPieces[] = {
    {0, 0, Kind::Well},
    {1, 0, Kind::Path},
    {2, 0, Kind::Path},
    {2, -1, Kind::Path},
    {2, 1, Kind::Path},
    {3, -1, Kind::Infuser, Element::Fire},
    {3, 1, Kind::Infuser, Element::Water},
    {4, -1, Kind::Path},
    {5, -1, Kind::Path},
    {6, -1, Kind::Path},
    {4, 1, Kind::Path},
    {5, 1, Kind::Path},
    {6, 1, Kind::Path},
    {6, 0, Kind::Combiner},
    {7, 0, Kind::Path},
    {8, 0, Kind::Mint},
    {5, -2, Kind::Path},
    {5, -3, Kind::Lab},
    {1, 1, Kind::Path},
    {1, 2, Kind::Path},
    {1, 3, Kind::Condenser},
    {2, 3, Kind::Mint},
    {-2, -3, Kind::Pylon},
    {-5, 4, Kind::Beacon},
    {-5, 1, Kind::Tower},
    {7, 3, Kind::Tower},
    {6, 4, Kind::Portal},
};

static World charge(World world, Tile tile, float energy) {
    world.structures.at(tile).energy = energy;
    return world;
}

static World arm(World world, Tile tile, Element element, int count) {
    Structure& tower = world.structures.at(tile);
    tower.tint = element;
    tower.inputs.assign(static_cast<std::size_t>(count), Orb{element, 6});
    return world;
}

static World prime(World world, Tile tile, std::vector<Orb> inputs) {
    world.structures.at(tile).inputs = std::move(inputs);
    return world;
}

static World primeMachines(World world, Tile well) {
    const auto at = [well](int col, int row) { return Tile{well.col + col, well.row + row}; };
    const Orb raw{Element::Raw, 4};
    const Orb fire{Element::Fire, 4};
    const Orb water{Element::Water, 4};
    world = prime(std::move(world), at(6, 0), {fire, water, water, fire, water});
    world = prime(std::move(world), at(1, 3), {raw, raw});
    world = prime(std::move(world), at(8, 0), {{Element::Steam, 4}, {Element::Steam, 4}});
    world = prime(std::move(world), at(2, 3), {{Element::Raw, 12}});
    world = prime(std::move(world), at(3, -1), {raw});
    return prime(std::move(world), at(3, 1), {raw});
}

static World layOut(World world, Tile well) {
    const auto at = [well](int col, int row) { return Tile{well.col + col, well.row + row}; };
    for (const DemoPiece& piece : demoPieces) {
        world = put(std::move(world), at(piece.col, piece.row), piece.kind, Dir::East, 0);
        world.structures.at(at(piece.col, piece.row)).tint = piece.element;
    }
    world = charge(std::move(world), at(-5, 4), 120.0F);
    world = charge(std::move(world), at(6, 4), 22.0F);
    world = arm(std::move(world), at(-5, 1), Element::Lightning, 5);
    return arm(std::move(world), at(7, 3), Element::Ice, 6);
}

static World raiseWalls(World world, Tile well) {
    for (int row = -4; row <= 6; ++row) {
        world = put(std::move(world), {well.col + 10, well.row + row}, Kind::Wall, Dir::East, 0);
    }
    for (int col = 8; col <= 9; ++col) {
        world = put(std::move(world), {well.col + col, well.row - 4}, Kind::Wall, Dir::East, 0);
    }
    world.structures.at({well.col + 10, well.row + 5}).hp = structureMaxHp(Kind::Wall) * 0.6F;
    world.structures.at({well.col + 10, well.row + 2}).hp = structureMaxHp(Kind::Wall) * 0.75F;
    for (const int row : {2, 5}) {
        const Vec pos{static_cast<float>(well.col) + 11.6F,
                      static_cast<float>(well.row + row) + 0.5F};
        world.creatures.push_back({pos, 60.0F, 60.0F, 0});
    }
    return world;
}

static World addCreatures(World world, Tile well) {
    for (int i = 0; i < 4; ++i) {
        const float angle = -0.6F + static_cast<float>(i) * 0.45F;
        const Vec pos{static_cast<float>(well.col) + 7.0F + std::cos(angle) * 9.0F,
                      static_cast<float>(well.row) + 1.0F + std::sin(angle) * 9.0F};
        constexpr CreatureKind kinds[] = {CreatureKind::Shade, CreatureKind::Brute,
                                          CreatureKind::Wisp, CreatureKind::Shade};
        world.creatures.push_back({pos, 60.0F, 60.0F, 100000, kinds[i]});
    }
    return world;
}

static World seatHeart(World world, Tile tile) {
    const std::optional<Tile> old = heartTile(world);
    if (old) {
        world.structures.erase(*old);
    }
    world = put(std::move(world), tile, Kind::Heart, Dir::East, 0);
    world.structures.at(tile).hp = structureMaxHp(Kind::Heart) * 0.72F;
    world.heartHome = tile;
    return world;
}

static World setDemand(World world) {
    world.researchLevel = 2;
    world.demand = demandFor(world.seed, world.researchLevel);
    world.demand.element = Element::Fire;
    world.demand.delivered = world.demand.needed * 2 / 5;
    world.essence = 140;
    world.heartShards = maxHeartShards(world.difficulty) - 1;
    return world;
}

static World tapRedLeyline(World world, Tile well) {
    const std::optional<Tile> red = searchRings(well, 14, [&world](Tile tile) {
        return terrainAt(world, tile) == Terrain::Leyline &&
               leylineTier(world, tile) == LeylineTier::Red && structureAt(world, tile) == nullptr;
    });
    if (red) {
        world = put(std::move(world), *red, Kind::Tower, Dir::East, 0);
    }
    return world;
}

World demoWorld(std::uint64_t seed) {
    World world = newWorld(seed);
    world.knowledge.runes.fill(true);
    world.knowledge.kinds.fill(true);
    const Tile well = nearestBlueLeyline(world);
    for (int row = -6; row <= 7; ++row) {
        for (int col = -8; col <= 12; ++col) {
            const Tile tile{well.col + col, well.row + row};
            if (terrainAt(world, tile) == Terrain::Void) {
                world.terrainEdits[tile] = Terrain::Ground;
            }
        }
    }
    world = seatHeart(std::move(world), {well.col - 2, well.row + 2});
    world = layOut(std::move(world), well);
    world = primeMachines(std::move(world), well);
    world = setDemand(std::move(world));
    world = tapRedLeyline(std::move(world), well);
    world.player = tileCenter({well.col + 2, well.row + 1});
    world = raiseWalls(std::move(world), well);
    world = addCreatures(std::move(world), well);
    world.tick = firstPulseOf(world) - 20 * ticksPerSecond;
    return world;
}

} // namespace ley
