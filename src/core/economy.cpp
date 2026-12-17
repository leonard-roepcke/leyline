#include <algorithm>
#include <cmath>

#include "core/random.hpp"
#include "core/world.hpp"

namespace ley {

int costOf(Kind kind) {
    constexpr int table[] = {1, 20, 25, 35, 45, 60, 120, 3, 0, 40, 50, 70, 25, 45, 15};
    return table[static_cast<int>(kind)];
}

int refundOf(Kind kind) {
    return costOf(kind) / 2;
}

int unlockLevel(Kind kind) {
    switch (kind) {
    case Kind::Condenser:
    case Kind::Pylon:
        return 2;
    case Kind::Combiner:
    case Kind::Grower:
        return 3;
    case Kind::Portal:
        return 4;
    default:
        return 1;
    }
}

std::vector<Kind> unlockedAt(int level) {
    std::vector<Kind> kinds;
    for (int i = 0; i < structureKindCount; ++i) {
        const auto kind = static_cast<Kind>(i);
        if (kind != Kind::Heart && kind != Kind::Glyph && unlockLevel(kind) == level) {
            kinds.push_back(kind);
        }
    }
    return kinds;
}

bool kindAvailable(const World& world, Kind kind) {
    if (kind == Kind::Heart || !world.knowledge.kinds[static_cast<int>(kind)]) {
        return false;
    }
    return world.researchLevel >= unlockLevel(kind);
}

int placementCost(const World& world, const Placement& placement) {
    const Structure* existing = structureAt(world, placement.tile);
    const bool repoint =
        existing != nullptr && existing->kind == Kind::Path && placement.kind == Kind::Path;
    return repoint ? 0 : costOf(placement.kind);
}

bool canAfford(const World& world, Kind kind) {
    return world.essence >= costOf(kind);
}

std::vector<BuildOption> buildOptions(const World& world) {
    using enum Element;
    const std::pair<Kind, Element> order[] = {
        {Kind::Path, Raw},      {Kind::Well, Raw},    {Kind::Infuser, Fire}, {Kind::Infuser, Water},
        {Kind::Infuser, Earth}, {Kind::Infuser, Air}, {Kind::Combiner, Raw}, {Kind::Condenser, Raw},
        {Kind::Mint, Raw},      {Kind::Lab, Raw},     {Kind::Tower, Raw},    {Kind::Beacon, Raw},
        {Kind::Wall, Raw},      {Kind::Pylon, Raw},   {Kind::Grower, Raw},   {Kind::Portal, Raw}};
    std::vector<BuildOption> options;
    for (const auto& [kind, element] : order) {
        options.push_back({kind, element, kindAvailable(world, kind), costOf(kind)});
    }
    return options;
}

static int elementFactor(Element element) {
    if (element == Element::Raw) {
        return 1;
    }
    return isCompound(element) ? 5 : 2;
}

static int tierWorth(LeylineTier tier) {
    constexpr int table[] = {1, 4, 16};
    return table[static_cast<int>(tier)];
}

int mintValue(const Orb& orb) {
    return elementFactor(orb.element) * tierWorth(orbTier(orb));
}

int orbValue(const Orb& orb) {
    return mintValue(orb);
}

bool meetsDemand(const Demand& demand, const Orb& orb) {
    return orb.element == demand.element &&
           static_cast<int>(orbTier(orb)) >= static_cast<int>(demand.tier);
}

int demandCredit(const Demand& demand, const Orb& orb) {
    if (!meetsDemand(demand, orb)) {
        return 0;
    }
    return tierWorth(orbTier(orb)) / tierWorth(demand.tier);
}

static Demand lateDemand(std::uint64_t seed, int level) {
    using enum Element;
    constexpr Element bases[] = {Fire, Water, Earth, Air};
    constexpr Element compounds[] = {Steam, Magma, Lightning, Life, Ice, Crystal};
    const std::uint64_t pick = hashOf(seed, level, 0, 62);
    const int needed = std::min(10 + 4 * (level - 7), 60);
    if (level % 2 == 1) {
        const LeylineTier tier = level % 4 == 1 ? LeylineTier::Gold : LeylineTier::Red;
        return {compounds[pick % 6U], tier, needed / 2 + 2, 0};
    }
    return {bases[pick % 4U], LeylineTier::Gold, needed / 2 + 2, 0};
}

Demand demandFor(std::uint64_t seed, int level) {
    using enum Element;
    const bool fireFirst = hashOf(seed, 0, 0, 61) % 2U == 0U;
    const bool earthFirst = hashOf(seed, 0, 0, 63) % 2U == 0U;
    switch (std::max(level, 1)) {
    case 1:
        return {Raw, LeylineTier::Blue, 15, 0};
    case 2:
        return {fireFirst ? Fire : Water, LeylineTier::Blue, 15, 0};
    case 3:
        return {Raw, LeylineTier::Red, 10, 0};
    case 4:
        return {Steam, LeylineTier::Blue, 10, 0};
    case 5:
        return {earthFirst ? Earth : Air, LeylineTier::Red, 12, 0};
    case 6:
        return {Raw, LeylineTier::Gold, 6, 0};
    default:
        return lateDemand(seed, level);
    }
}

int killBounty(CreatureKind kind, int wave) {
    const int scale = kind == CreatureKind::Brute ? 3 : 1;
    return scale * (1 + std::max(wave, 0) / 4);
}

int digestTicks(Kind kind) {
    switch (kind) {
    case Kind::Mint:
        return mintTicks;
    case Kind::Lab:
        return labTicks;
    case Kind::Infuser:
        return infuserTicks;
    case Kind::Combiner:
        return combinerTicks;
    case Kind::Condenser:
        return condenserTicks;
    default:
        return 1;
    }
}

int maxHeartShards(Difficulty difficulty) {
    switch (difficulty) {
    case Difficulty::Easy:
        return 5;
    case Difficulty::Hard:
        return 1;
    default:
        return 3;
    }
}

bool gameOver(const World& world) {
    return world.heartShards <= 0;
}

int mintCount(const World& world) {
    return static_cast<int>(std::ranges::count_if(
        world.structures, [](const auto& entry) { return entry.second.kind == Kind::Mint; }));
}

std::optional<Tile> heartTile(const World& world) {
    const Structure* heart = structureAt(world, world.heartHome);
    if (heart == nullptr || heart->kind != Kind::Heart) {
        return std::nullopt;
    }
    return world.heartHome;
}

float heartRadius(int level) {
    return std::min(20.0F, 10.0F + 1.5F * static_cast<float>(level - 1));
}

std::vector<LightSource> sanctuarySources(const World& world) {
    std::vector<LightSource> sources;
    for (const auto& [tile, structure] : world.structures) {
        if (structure.kind == Kind::Beacon) {
            sources.push_back({tileCenter(tile), beaconRadius(structure.energy)});
        }
        if (structure.kind == Kind::Heart) {
            sources.push_back({tileCenter(tile), heartRadius(world.researchLevel)});
        }
    }
    return sources;
}

bool inSanctuary(const World& world, Tile tile) {
    return lightFrom(sanctuarySources(world), tileCenter(tile)) >= sanctuaryLight;
}

float regenPerTick(Kind kind) {
    return structureMaxHp(kind) * 0.02F / static_cast<float>(ticksPerSecond);
}

} // namespace ley
