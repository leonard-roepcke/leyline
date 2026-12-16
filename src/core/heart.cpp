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
    world.demand.delivered = 0;
    world.structures[*site] = heart;
    world.events.push_back({EventKind::HeartFormed, tileCenter(*site), Element::Raw});
    return world;
}

static World levelUp(World world, Tile tile) {
    world.heartLevel += 1;
    world.essence += levelBonus(world.heartLevel);
    world.demand = demandFor(world.seed, world.heartLevel);
    world.structures.at(tile).hp = structureMaxHp(Kind::Heart);
    world.events.push_back({EventKind::LevelUp, tileCenter(tile), world.demand.element});
    return world;
}

static World deliver(World world, Tile tile, const Orb& orb) {
    world.essence += deliveryValue(world, orb);
    world.events.push_back({EventKind::Earned, tileCenter(tile), orb.element});
    if (orb.element != world.demand.element) {
        return world;
    }
    world.demand.delivered += demandCredit(orb);
    if (world.demand.delivered < world.demand.needed) {
        return world;
    }
    return levelUp(std::move(world), tile);
}

static World digest(World world, Tile tile) {
    Structure& heart = world.structures.at(tile);
    if (heart.timer > 0) {
        heart.timer -= 1;
        return world;
    }
    if (heart.inputs.empty()) {
        return world;
    }
    const Orb orb = heart.inputs.front();
    heart.inputs.erase(heart.inputs.begin());
    heart.timer = digestTicks(world.heartLevel);
    heart.tint = orb.element;
    return deliver(std::move(world), tile, orb);
}

World runHeart(World world) {
    const std::optional<Tile> tile = heartTile(world);
    if (!tile) {
        return reformHeart(std::move(world));
    }
    world.heartTimer = 0;
    return digest(std::move(world), *tile);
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
