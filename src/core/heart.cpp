#include <algorithm>

#include "core/systems.hpp"

namespace ley {

static bool freeSite(const World& world, Tile tile) {
    return terrainAt(world, tile) == Terrain::Ground && structureAt(world, tile) == nullptr;
}

static World reformHeart(World world) {
    world.heartTimer += 1;
    if (world.heartTimer < heartReformTicks) {
        return world;
    }
    const std::optional<Tile> site =
        searchRings(world.heartHome, 12, [&world](Tile tile) { return freeSite(world, tile); });
    if (!site) {
        return world;
    }
    Structure heart;
    heart.kind = Kind::Heart;
    heart.hp = 0.5F * structureMaxHp(Kind::Heart);
    world.heartHome = *site;
    world.heartTimer = 0;
    world.structures[*site] = heart;
    world.events.push_back({EventKind::HeartFormed, tileCenter(*site), Element::Raw});
    return world;
}

World shatterHeart(World world, Tile tile) {
    world.heartShards = std::max(0, world.heartShards - 1);
    world.heartTimer = 0;
    world.events.push_back(
        {EventKind::HeartShattered, tileCenter(tile), Element::Raw, world.heartShards});
    if (gameOver(world)) {
        world.events.push_back({EventKind::GameOver, tileCenter(tile), Element::Raw, world.wave});
    }
    return world;
}

static World burnInputs(World world) {
    for (auto& [tile, structure] : world.structures) {
        if (structure.kind == Kind::Heart || structure.kind == Kind::Pylon) {
            structure.inputs.clear();
        }
    }
    return world;
}

World runHeart(World world) {
    world = burnInputs(std::move(world));
    if (!heartTile(world)) {
        return reformHeart(std::move(world));
    }
    world.heartTimer = 0;
    return world;
}

World runRegeneration(World world) {
    const std::vector<LightSource> sources = sanctuarySources(world);
    for (auto& [tile, structure] : world.structures) {
        if (lightFrom(sources, tileCenter(tile)) < sanctuaryLight) {
            continue;
        }
        const float cap = structureMaxHp(structure.kind);
        structure.hp = std::min(cap, structure.hp + regenPerTick(structure.kind));
    }
    return world;
}

} // namespace ley
