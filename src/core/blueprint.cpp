#include <algorithm>

#include "core/world.hpp"

namespace ley {

static constexpr int blueprintReach = 7;

struct Site {
    const World& world;
    bool groundOnly;

    [[nodiscard]] bool free(Tile tile) const {
        const Terrain terrain = terrainAt(world, tile);
        if (terrain == Terrain::Void || tile == world.heartHome) {
            return false;
        }
        const float reach = heartRadius(1) - 2.5F;
        if (distance(tileCenter(tile), tileCenter(world.heartHome)) > reach) {
            return false;
        }
        return !groundOnly || terrain == Terrain::Ground;
    }
};

static std::vector<Placement> chainFrom(Tile well, Dir dir, int length) {
    std::vector<Placement> chain{{well, Kind::Well, dir, 0}};
    Tile tile = well;
    for (int i = 0; i < length; ++i) {
        tile = neighbor(tile, dir);
        chain.push_back({tile, Kind::Path, dir, 0});
    }
    chain.push_back({neighbor(tile, dir), Kind::Mint, dir, 0});
    return chain;
}

static bool fits(const Site& site, const std::vector<Placement>& chain) {
    return std::ranges::all_of(chain.begin() + 1, chain.end(),
                               [&site](const Placement& part) { return site.free(part.tile); });
}

static std::vector<Placement> chainAt(const Site& site, Tile well) {
    if (terrainAt(site.world, well) != Terrain::Leyline || !site.free(well)) {
        return {};
    }
    for (const int length : {3, 2}) {
        for (const Dir dir : allDirs) {
            std::vector<Placement> chain = chainFrom(well, dir, length);
            if (fits(site, chain)) {
                return chain;
            }
        }
    }
    return {};
}

static std::vector<Placement> searchChain(const Site& site) {
    for (int radius = 1; radius <= blueprintReach; ++radius) {
        for (int i = 0; i < 8 * radius; ++i) {
            std::vector<Placement> chain = chainAt(site, ringTile(site.world.heartHome, radius, i));
            if (!chain.empty()) {
                return chain;
            }
        }
    }
    return {};
}

std::vector<Placement> starterBlueprint(const World& world) {
    World bare;
    bare.seed = world.seed;
    bare.terrainEdits = world.terrainEdits;
    bare.heartHome = world.heartHome;
    std::vector<Placement> chain = searchChain(Site{bare, true});
    return chain.empty() ? searchChain(Site{bare, false}) : chain;
}

bool placementBuilt(const World& world, const Placement& placement) {
    const Structure* structure = structureAt(world, placement.tile);
    return structure != nullptr && structure->kind == placement.kind;
}

bool blueprintDone(const World& world) {
    if (mintCount(world) > 0) {
        return true;
    }
    const std::vector<Placement> chain = starterBlueprint(world);
    return std::ranges::all_of(
        chain, [&world](const Placement& part) { return placementBuilt(world, part); });
}

} // namespace ley
