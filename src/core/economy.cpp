#include <algorithm>
#include <cmath>

#include "core/random.hpp"
#include "core/world.hpp"

namespace ley {

int costOf(Kind kind) {
    constexpr int table[] = {1, 20, 25, 35, 45, 60, 120, 3, 0};
    return table[static_cast<int>(kind)];
}

int refundOf(Kind kind) {
    return costOf(kind) / 2;
}

int unlockLevel(Kind kind) {
    switch (kind) {
    case Kind::Grower:
        return 2;
    case Kind::Portal:
        return 3;
    default:
        return 1;
    }
}

bool kindAvailable(const World& world, Kind kind) {
    if (kind == Kind::Heart || !world.knowledge.kinds[static_cast<int>(kind)]) {
        return false;
    }
    return world.heartLevel >= unlockLevel(kind);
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

static int tierValue(Element element) {
    switch (element) {
    case Element::Raw:
        return 1;
    case Element::Fire:
    case Element::Water:
    case Element::Earth:
    case Element::Air:
        return 2;
    default:
        return 5;
    }
}

int orbValue(const Orb& orb) {
    return tierValue(orb.element) * std::max(orb.power, 0) / 4;
}

int deliveryValue(const World& world, const Orb& orb) {
    const int multiplier = orb.element == world.demand.element ? 2 : 1;
    return orbValue(orb) * multiplier;
}

int demandCredit(const Orb& orb) {
    return std::max(1, orb.power / 4);
}

static Element demandElement(std::uint64_t seed, int level) {
    using enum Element;
    const bool fireFirst = hashOf(seed, 0, 0, 61) % 2U == 0U;
    if (level <= 2) {
        return (level == 1) == fireFirst ? Fire : Water;
    }
    if (level == 3) {
        return Steam;
    }
    constexpr Element bases[] = {Earth, Air, Fire, Water};
    constexpr Element compounds[] = {Magma, Life, Lightning, Crystal, Ice, Steam};
    const std::uint64_t pick = hashOf(seed, level, 0, 62);
    if (level == 4) {
        return bases[pick % 2U];
    }
    return level % 2 == 0 ? bases[pick % 4U] : compounds[pick % 6U];
}

static bool compound(Element element) {
    return static_cast<int>(element) >= static_cast<int>(Element::Steam);
}

Demand demandFor(std::uint64_t seed, int level) {
    const Element element = demandElement(seed, level);
    constexpr int early[] = {20, 30, 24};
    if (level <= 3) {
        return {element, early[std::max(level, 1) - 1], 0};
    }
    const int base = std::min(20 + 10 * (level - 1), 200);
    return {element, compound(element) ? base * 7 / 10 : base, 0};
}

int levelBonus(int level) {
    return 25 * level;
}

int killBounty(CreatureKind kind, int wave) {
    const int scale = kind == CreatureKind::Brute ? 3 : 1;
    return scale * (2 + std::max(wave, 0) / 3);
}

int digestTicks(int level) {
    return std::max(15, 90 - 8 * (level - 1));
}

std::optional<Tile> heartTile(const World& world) {
    const Structure* heart = structureAt(world, world.heartHome);
    if (heart == nullptr || heart->kind != Kind::Heart) {
        return std::nullopt;
    }
    return world.heartHome;
}

float heartRadius(int level) {
    return std::min(14.0F, 6.5F + static_cast<float>(level - 1));
}

std::vector<LightSource> sanctuarySources(const World& world) {
    std::vector<LightSource> sources;
    for (const auto& [tile, structure] : world.structures) {
        if (structure.kind == Kind::Beacon) {
            sources.push_back({tileCenter(tile), beaconRadius(structure.energy)});
        }
        if (structure.kind == Kind::Heart) {
            sources.push_back({tileCenter(tile), heartRadius(world.heartLevel)});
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
