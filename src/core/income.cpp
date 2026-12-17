#include <vector>

#include "core/systems.hpp"

namespace ley {

static World mintOne(World world, Tile tile) {
    Structure& mint = world.structures.at(tile);
    if (mint.timer > 0) {
        mint.timer -= 1;
        return world;
    }
    if (mint.inputs.empty()) {
        return world;
    }
    const Orb orb = mint.inputs.front();
    mint.inputs.erase(mint.inputs.begin());
    mint.timer = mintTicks;
    mint.tint = orb.element;
    const int value = mintValue(orb);
    world.essence += value;
    world.events.push_back({EventKind::Earned, tileCenter(tile), orb.element, value});
    return world;
}

World runMints(World world) {
    std::vector<Tile> mints;
    for (const auto& [tile, structure] : world.structures) {
        if (structure.kind == Kind::Mint) {
            mints.push_back(tile);
        }
    }
    for (const Tile tile : mints) {
        world = mintOne(std::move(world), tile);
    }
    return world;
}

static World completeResearch(World world, Tile tile) {
    world.researchLevel += 1;
    world.demand = demandFor(world.seed, world.researchLevel);
    const std::optional<Tile> heart = heartTile(world);
    if (heart) {
        world.structures.at(*heart).hp = structureMaxHp(Kind::Heart);
    }
    world.events.push_back(
        {EventKind::Researched, tileCenter(tile), world.demand.element, world.researchLevel});
    return world;
}

static World study(World world, Tile tile) {
    Structure& lab = world.structures.at(tile);
    if (lab.timer > 0) {
        lab.timer -= 1;
        return world;
    }
    if (lab.inputs.empty()) {
        return world;
    }
    const Orb orb = lab.inputs.front();
    lab.inputs.erase(lab.inputs.begin());
    const int credit = demandCredit(world.demand, orb);
    if (credit == 0) {
        return world;
    }
    lab.timer = labTicks;
    lab.tint = orb.element;
    world.demand.delivered += credit;
    if (world.demand.delivered < world.demand.needed) {
        return world;
    }
    return completeResearch(std::move(world), tile);
}

World runLabs(World world) {
    std::vector<Tile> labs;
    for (const auto& [tile, structure] : world.structures) {
        if (structure.kind == Kind::Lab) {
            labs.push_back(tile);
        }
    }
    for (const Tile tile : labs) {
        world = study(std::move(world), tile);
    }
    return world;
}

} // namespace ley
