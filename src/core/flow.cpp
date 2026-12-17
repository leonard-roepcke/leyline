#include <algorithm>
#include <cmath>
#include <numeric>

#include "core/connectors.hpp"
#include "core/systems.hpp"

namespace ley {

static constexpr float orbSpeed = 0.06F;
static constexpr int maxGlyphOutputs = 8;

int inputCapacity(Kind kind) {
    switch (kind) {
    case Kind::Path:
    case Kind::Well:
    case Kind::Wall:
    case Kind::Heart:
    case Kind::Pylon:
        return 0;
    case Kind::Glyph:
        return 4;
    default:
        return 6;
    }
}

using Occupancy = std::vector<bool>;

static Occupancy occupancy(const World& world, const FlowTopology& topology) {
    Occupancy occupied(topology.tiles.size(), false);
    for (const MovingOrb& moving : world.orbs) {
        const int index = connectorIndex(topology, moving.tile);
        if (index >= 0) {
            occupied[static_cast<std::size_t>(index)] = true;
        }
    }
    return occupied;
}

static bool deliverInplace(World& world, const FlowTopology& topology, Occupancy& occupied,
                           const Orb& orb, Tile from, Dir dir) {
    const Tile target = neighbor(from, dir);
    const int connector = connectorIndex(topology, target);
    if (connector >= 0) {
        if (occupied[static_cast<std::size_t>(connector)]) {
            return false;
        }
        world.orbs.push_back({orb, target, 0.0F, opposite(dir), std::nullopt});
        occupied[static_cast<std::size_t>(connector)] = true;
        return true;
    }
    Structure& consumer = world.structures.at(target);
    if (!hasRoom(consumer)) {
        return false;
    }
    consumer.inputs.push_back(orb);
    return true;
}

static void emitInplace(World& world, const FlowTopology& topology, Occupancy& occupied,
                        Tile tile) {
    Structure& source = world.structures.at(tile);
    for (int attempt = 0; attempt < 4 && !source.outputs.empty(); ++attempt) {
        const Dir dir = allDirs[(source.robin + attempt) % 4];
        if (!canFeed(world, topology, tile, neighbor(tile, dir)) ||
            !deliverInplace(world, topology, occupied, source.outputs.front(), tile, dir)) {
            continue;
        }
        source.outputs.erase(source.outputs.begin());
        source.robin = (source.robin + attempt + 1) % 4;
        return;
    }
}

World runWells(World world) {
    const auto shared = flowTopology(world);
    const FlowTopology& topology = *shared;
    Occupancy occupied = occupancy(world, topology);
    for (auto& [tile, structure] : world.structures) {
        if (structure.kind != Kind::Well) {
            continue;
        }
        structure.timer -= 1;
        if (structure.timer <= 0 && structure.outputs.size() < 2) {
            structure.outputs.push_back(wellOrb(world, tile));
            structure.timer = wellPeriodAt(world, tile);
        }
        emitInplace(world, topology, occupied, tile);
    }
    return world;
}

World emitOutputs(World world, Kind kind) {
    const auto shared = flowTopology(world);
    const FlowTopology& topology = *shared;
    Occupancy occupied = occupancy(world, topology);
    for (auto& [tile, structure] : world.structures) {
        if (structure.kind == kind && !structure.outputs.empty()) {
            emitInplace(world, topology, occupied, tile);
        }
    }
    return world;
}

struct Network {
    const FlowTopology& topology;
    const FlowRoutes& routes;
};

static bool targetFree(const World& world, const Network& net, const Occupancy& occupied, Tile tile,
                       Dir dir) {
    const Tile target = neighbor(tile, dir);
    const int connector = connectorIndex(net.topology, target);
    if (connector >= 0) {
        return !occupied[static_cast<std::size_t>(connector)];
    }
    const Structure* structure = structureAt(world, target);
    return structure != nullptr && hasRoom(*structure);
}

struct Pass {
    std::uint8_t mask = 0;
    bool allowBack = false;
};

static std::optional<Dir> chooseExit(const World& world, const Network& net,
                                     const Occupancy& occupied, const MovingOrb& moving) {
    const auto index = static_cast<std::size_t>(connectorIndex(net.topology, moving.tile));
    const int robin = world.structures.at(moving.tile).robin;
    const Pass passes[] = {{net.routes.exits[index], false},
                           {net.routes.spill[index], false},
                           {net.routes.exits[index], true}};
    for (const Pass& pass : passes) {
        for (int i = 0; i < 4; ++i) {
            const Dir dir = allDirs[(robin + i) % 4];
            const bool usable =
                (pass.mask & dirBit(dir)) != 0 && (pass.allowBack || moving.from != dir);
            if (usable && targetFree(world, net, occupied, moving.tile, dir)) {
                return dir;
            }
        }
    }
    return std::nullopt;
}

static bool headInplace(World& world, const Network& net, const Occupancy& occupied,
                        MovingOrb& moving) {
    const auto index = static_cast<std::size_t>(connectorIndex(net.topology, moving.tile));
    if (moving.heading && (net.routes.spill[index] & dirBit(*moving.heading)) != 0) {
        return true;
    }
    moving.heading = chooseExit(world, net, occupied, moving);
    if (moving.heading) {
        world.structures.at(moving.tile).robin = (static_cast<int>(*moving.heading) + 1) % 4;
    }
    return moving.heading.has_value();
}

enum class Advance : std::uint8_t { Stay, Moved, Absorbed };

static Advance crossInplace(World& world, const Network& net, Occupancy& occupied,
                            MovingOrb& moving) {
    const Tile target = neighbor(moving.tile, *moving.heading);
    const auto here = static_cast<std::size_t>(connectorIndex(net.topology, moving.tile));
    const int connector = connectorIndex(net.topology, target);
    if (connector >= 0) {
        occupied[here] = false;
        occupied[static_cast<std::size_t>(connector)] = true;
        moving.tile = target;
        moving.progress -= 1.0F;
        moving.from = opposite(*moving.heading);
        moving.heading.reset();
        return Advance::Moved;
    }
    world.structures.at(target).inputs.push_back(moving.orb);
    occupied[here] = false;
    return Advance::Absorbed;
}

static Advance arriveInplace(World& world, const Network& net, Occupancy& occupied,
                             MovingOrb& moving) {
    if (targetFree(world, net, occupied, moving.tile, *moving.heading)) {
        return crossInplace(world, net, occupied, moving);
    }
    const std::optional<Dir> detour = chooseExit(world, net, occupied, moving);
    if (detour && detour != moving.heading) {
        moving.heading = detour;
        world.structures.at(moving.tile).robin = (static_cast<int>(*detour) + 1) % 4;
        moving.progress = 0.5F;
        return Advance::Stay;
    }
    moving.progress = 1.0F;
    return Advance::Stay;
}

static Advance advanceInplace(World& world, const Network& net, Occupancy& occupied,
                              MovingOrb& moving) {
    if (connectorIndex(net.topology, moving.tile) < 0) {
        return Advance::Stay;
    }
    moving.progress += orbSpeed;
    if (moving.progress < 0.5F) {
        return Advance::Stay;
    }
    if (!headInplace(world, net, occupied, moving)) {
        moving.progress = 0.5F;
        return Advance::Stay;
    }
    return moving.progress < 1.0F ? Advance::Stay : arriveInplace(world, net, occupied, moving);
}

World moveOrbs(World world) {
    const auto shared = flowTopology(world);
    const FlowTopology& topology = *shared;
    const FlowRoutes routes = flowRoutes(world, topology);
    const Network net{topology, routes};
    Occupancy occupied = occupancy(world, topology);
    std::vector<std::size_t> order(world.orbs.size());
    std::iota(order.begin(), order.end(), std::size_t{0});
    std::ranges::stable_sort(order, [&world](std::size_t left, std::size_t right) {
        return world.orbs[left].progress > world.orbs[right].progress;
    });
    std::vector<bool> absorbed(world.orbs.size(), false);
    for (const std::size_t index : order) {
        absorbed[index] =
            advanceInplace(world, net, occupied, world.orbs[index]) == Advance::Absorbed;
    }
    std::vector<MovingOrb> kept;
    for (std::size_t i = 0; i < world.orbs.size(); ++i) {
        if (!absorbed[i]) {
            kept.push_back(world.orbs[i]);
        }
    }
    world.orbs = std::move(kept);
    return world;
}

static Structure processGlyph(Structure glyph, const Recipe& recipe) {
    if (glyph.timer > 0) {
        glyph.timer -= 1;
        return glyph;
    }
    const auto arity = static_cast<std::size_t>(recipeArity(recipe));
    if (!glyph.outputs.empty() || glyph.inputs.size() < arity) {
        return glyph;
    }
    const auto split = glyph.inputs.begin() + static_cast<std::ptrdiff_t>(arity);
    std::vector<Orb> taken(glyph.inputs.begin(), split);
    glyph.inputs.erase(glyph.inputs.begin(), split);
    glyph.outputs = applyRecipe(recipe, std::move(taken));
    if (glyph.outputs.size() > maxGlyphOutputs) {
        glyph.outputs.resize(maxGlyphOutputs);
    }
    if (!glyph.outputs.empty()) {
        glyph.tint = glyph.outputs.front().element;
    }
    glyph.timer = recipeTicks(recipe);
    return glyph;
}

World runGlyphs(World world) {
    const auto shared = flowTopology(world);
    const FlowTopology& topology = *shared;
    Occupancy occupied = occupancy(world, topology);
    for (auto& [tile, structure] : world.structures) {
        if (structure.kind != Kind::Glyph) {
            continue;
        }
        const auto slot = static_cast<std::size_t>(std::clamp(structure.slot, 0, glyphSlots - 1));
        structure = processGlyph(std::move(structure), world.recipes[slot]);
        emitInplace(world, topology, occupied, tile);
    }
    return world;
}

} // namespace ley
