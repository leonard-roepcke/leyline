#include <algorithm>
#include <cmath>
#include <optional>
#include <vector>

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

struct DemoPiece {
    int col;
    int row;
    Kind kind;
    Dir dir;
    int slot;
};

static constexpr DemoPiece demoPieces[] = {
    {0, 0, Kind::Well, Dir::East, 0},   {1, 0, Kind::Path, Dir::East, 0},
    {2, 0, Kind::Path, Dir::East, 0},   {3, 0, Kind::Glyph, Dir::East, 1},
    {4, 0, Kind::Path, Dir::East, 0},   {5, 0, Kind::Path, Dir::East, 0},
    {6, 0, Kind::Tower, Dir::East, 0},  {3, 1, Kind::Path, Dir::South, 0},
    {3, 2, Kind::Path, Dir::South, 0},  {-5, 4, Kind::Beacon, Dir::East, 0},
    {0, -1, Kind::Path, Dir::North, 0}, {0, -2, Kind::Glyph, Dir::North, 2},
    {1, -2, Kind::Path, Dir::East, 0},  {2, -2, Kind::Path, Dir::East, 0},
    {3, -2, Kind::Path, Dir::North, 0}, {3, -3, Kind::Path, Dir::North, 0},
    {3, -4, Kind::Path, Dir::East, 0},  {4, -4, Kind::Tower, Dir::East, 0},
    {-1, 0, Kind::Path, Dir::West, 0},  {-2, 0, Kind::Path, Dir::South, 0},
    {-2, 1, Kind::Path, Dir::South, 0}, {-2, 2, Kind::Grower, Dir::South, 0},
    {6, 4, Kind::Portal, Dir::East, 0}, {-4, -3, Kind::Portal, Dir::North, 0},
    {-5, 1, Kind::Tower, Dir::East, 0}, {7, 3, Kind::Tower, Dir::East, 0},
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

static World layOut(World world, Tile well) {
    const auto at = [well](int col, int row) { return Tile{well.col + col, well.row + row}; };
    for (const DemoPiece& piece : demoPieces) {
        world = put(std::move(world), at(piece.col, piece.row), piece.kind, piece.dir, piece.slot);
    }
    world = charge(std::move(world), at(-5, 4), 120.0F);
    world = charge(std::move(world), at(-2, 2), 10.0F);
    world = charge(std::move(world), at(6, 4), 22.0F);
    world = charge(std::move(world), at(-4, -3), portalCharge);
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

static World setDemand(World world, Tile well) {
    const Orb raw{wellElement(world, well, 0), 4};
    const std::vector<Orb> made = applyRecipe(world.recipes[1], {raw});
    world.heartLevel = 2;
    world.demand = demandFor(world.seed, world.heartLevel);
    world.demand.element = made.empty() ? raw.element : made.front().element;
    world.demand.delivered = world.demand.needed * 2 / 5;
    world.essence = 30;
    return world;
}

static Dir stepToward(Tile from, Tile to, bool verticalFirst) {
    const bool vertical = verticalFirst ? from.row != to.row : from.col == to.col;
    if (vertical) {
        return to.row > from.row ? Dir::South : Dir::North;
    }
    return to.col > from.col ? Dir::East : Dir::West;
}

static std::vector<Placement> route(Tile from, Tile to, bool verticalFirst) {
    std::vector<Placement> steps;
    Tile at = neighbor(from, stepToward(from, to, verticalFirst));
    while (at != to) {
        const Dir dir = stepToward(at, to, verticalFirst);
        steps.push_back({at, Kind::Path, dir, 0});
        at = neighbor(at, dir);
    }
    return steps;
}

static World feedHeart(World world, Tile source) {
    for (const bool verticalFirst : {true, false}) {
        const std::vector<Placement> steps = route(source, world.heartHome, verticalFirst);
        const bool clear = std::ranges::none_of(steps, [&world](const Placement& step) {
            return structureAt(world, step.tile) != nullptr;
        });
        if (!clear) {
            continue;
        }
        for (const Placement& step : steps) {
            world = put(std::move(world), step.tile, Kind::Path, step.dir, 0);
        }
        return world;
    }
    return world;
}

static World tapLeylines(World world, Tile well) {
    const auto free = [&world](Tile tile) {
        return terrainAt(world, tile) == Terrain::Leyline && structureAt(world, tile) == nullptr;
    };
    const std::optional<Tile> node =
        searchRings(well, 9, [&](Tile tile) { return free(tile) && leylineNode(world, tile); });
    if (node) {
        world = put(std::move(world), *node, Kind::Well, Dir::East, 0);
        world = feedHeart(std::move(world), *node);
    }
    const std::optional<Tile> line = searchRings({well.col - 6, well.row - 1}, 6, [&](Tile tile) {
        return free(tile) && !leylineNode(world, tile);
    });
    if (line) {
        world = put(std::move(world), *line, Kind::Tower, Dir::East, 0);
    }
    return world;
}

World demoWorld(std::uint64_t seed) {
    World world = newWorld(seed);
    world.knowledge.runes.fill(true);
    world.knowledge.kinds.fill(true);
    world.recipes[1] = {Rune::Fire, Rune::Amplify, Rune::Split};
    world.recipes[2] = {Rune::Water, Rune::Air};
    const Tile well = nearestLeyline(world);
    for (int row = -6; row <= 7; ++row) {
        for (int col = -8; col <= 12; ++col) {
            const Tile tile{well.col + col, well.row + row};
            if (terrainAt(world, tile) == Terrain::Void) {
                world.terrainEdits[tile] = Terrain::Ground;
            }
        }
    }
    world = seatHeart(std::move(world), {well.col + 3, well.row + 3});
    world = layOut(std::move(world), well);
    world = setDemand(std::move(world), well);
    world = tapLeylines(std::move(world), well);
    world.player = tileCenter({well.col + 1, well.row + 2});
    world = raiseWalls(std::move(world), well);
    world = addCreatures(std::move(world), well);
    world.tick = firstPulseOf(world) - 20 * ticksPerSecond;
    return world;
}

} // namespace ley
