#include <algorithm>
#include <cmath>
#include <limits>

#include "core/systems.hpp"

namespace ley {

static constexpr float beaconDecay = 0.9993F;
static constexpr float growCost = 16.0F;
static constexpr float portalCharge = 48.0F;
static constexpr int growReach = 8;

static float beaconFactor(Element element) {
    switch (element) {
    case Element::Fire:
        return 1.5F;
    case Element::Lightning:
        return 2.0F;
    case Element::Life:
        return 3.0F;
    default:
        return 1.0F;
    }
}

static bool feedsGrower(Element element) {
    using enum Element;
    return element == Earth || element == Life || element == Crystal || element == Magma;
}

static bool feedsPortal(Element element) {
    using enum Element;
    return element == Air || element == Lightning || element == Ice || element == Steam ||
           element == Crystal;
}

static Structure absorbInputs(Structure structure) {
    for (const Orb& orb : structure.inputs) {
        const bool fits = structure.kind == Kind::Beacon ||
                          (structure.kind == Kind::Grower && feedsGrower(orb.element)) ||
                          (structure.kind == Kind::Portal && feedsPortal(orb.element));
        if (!fits) {
            continue;
        }
        const float factor = structure.kind == Kind::Beacon ? beaconFactor(orb.element) : 1.0F;
        structure.energy += static_cast<float>(orb.power) * factor;
        structure.tint = orb.element;
    }
    structure.inputs.clear();
    if (structure.kind == Kind::Beacon) {
        structure.energy *= beaconDecay;
    }
    if (structure.kind == Kind::Portal) {
        structure.energy = std::min(structure.energy, portalCharge);
    }
    return structure;
}

static bool touchesGround(const World& world, Tile tile) {
    return std::ranges::any_of(allDirs,
                               [&](Dir dir) { return walkable(world, neighbor(tile, dir)); });
}

static std::optional<Tile> growthTarget(const World& world, Tile origin, Dir dir) {
    std::optional<Tile> best;
    float bestScore = std::numeric_limits<float>::max();
    for (int dRow = -growReach; dRow <= growReach; ++dRow) {
        for (int dCol = -growReach; dCol <= growReach; ++dCol) {
            const Tile tile{origin.col + dCol, origin.row + dRow};
            if (walkable(world, tile) || !touchesGround(world, tile)) {
                continue;
            }
            const float along = static_cast<float>(dCol * dirCol(dir) + dRow * dirRow(dir));
            const float score =
                std::hypot(static_cast<float>(dCol), static_cast<float>(dRow)) - 1.5F * along;
            if (score < bestScore) {
                bestScore = score;
                best = tile;
            }
        }
    }
    return best;
}

static World growFrom(World world, Tile tile) {
    Structure& grower = world.structures.at(tile);
    if (grower.energy < growCost) {
        return world;
    }
    const std::optional<Tile> target = growthTarget(world, tile, grower.dir);
    if (!target) {
        return world;
    }
    world.structures.at(tile).energy -= growCost;
    world.terrainEdits[*target] = Terrain::Ground;
    world.events.push_back({EventKind::Grew, tileCenter(*target), Element::Earth});
    return world;
}

static std::optional<Tile> portalDestination(const World& world, Tile origin, Dir dir) {
    for (int reach = 90; reach < 400; reach += 3) {
        for (int side = 0; side < 30; ++side) {
            const int offset = (side % 2 == 0 ? 1 : -1) * (side / 2);
            const Tile tile{origin.col + dirCol(dir) * reach + dirRow(dir) * offset,
                            origin.row + dirRow(dir) * reach + dirCol(dir) * offset};
            if (terrainAt(world, tile) == Terrain::Ground) {
                return tile;
            }
        }
    }
    return std::nullopt;
}

static World teleportThrough(World world, Tile tile) {
    const Structure& portal = world.structures.at(tile);
    if (portal.energy < portalCharge || tileAt(world.player) != tile) {
        return world;
    }
    const std::optional<Tile> destination = portalDestination(world, tile, portal.dir);
    if (!destination) {
        return world;
    }
    world.structures.at(tile).energy = 0.0F;
    world.events.push_back({EventKind::Teleported, world.player, Element::Air});
    world.player = tileCenter(*destination);
    world.events.push_back({EventKind::Teleported, world.player, Element::Air});
    return world;
}

World runConsumers(World world) {
    std::vector<Tile> growers;
    std::vector<Tile> portals;
    for (auto& [tile, structure] : world.structures) {
        if (structure.kind == Kind::Beacon || structure.kind == Kind::Grower ||
            structure.kind == Kind::Portal) {
            structure = absorbInputs(std::move(structure));
        }
        if (structure.kind == Kind::Grower) {
            growers.push_back(tile);
        }
        if (structure.kind == Kind::Portal) {
            portals.push_back(tile);
        }
    }
    for (const Tile tile : growers) {
        world = growFrom(std::move(world), tile);
    }
    for (const Tile tile : portals) {
        world = teleportThrough(std::move(world), tile);
    }
    return world;
}

} // namespace ley
