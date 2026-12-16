#include "core/world.hpp"

#include <algorithm>
#include <cmath>

#include "core/random.hpp"
#include "core/walls.hpp"

namespace ley {

static constexpr int relicCell = 20;

static bool ancientLeyline(Tile tile) {
    const auto col = static_cast<float>(tile.col);
    return std::abs(col) < 9.0F &&
           tile.row == static_cast<int>(std::lround(3.0F + 2.0F * std::sin(col / 4.0F)));
}

static int floorDiv(int value, int divisor) {
    return value >= 0 ? value / divisor : (value - divisor + 1) / divisor;
}

Terrain baseTerrain(std::uint64_t seed, Tile tile) {
    const auto col = static_cast<float>(tile.col);
    const auto row = static_cast<float>(tile.row);
    const float dist = std::hypot(col, row);
    const float bias = 0.6F * std::max(0.0F, 1.0F - dist / 24.0F);
    const float land = fractalNoise(seed, col / 34.0F, row / 34.0F, 4) + bias;
    if (land < 0.55F) {
        return Terrain::Void;
    }
    const auto ridge = [seed](float atCol, float atRow) {
        return fractalNoise(seed + 101U, atCol / 20.0F, atRow / 20.0F, 3) > 0.5F;
    };
    const bool side = ridge(col, row);
    const bool crossing = side != ridge(col + 1.0F, row) || side != ridge(col, row + 1.0F);
    return ancientLeyline(tile) || crossing ? Terrain::Leyline : Terrain::Ground;
}

static constexpr Element baseElements[] = {Element::Fire, Element::Water, Element::Earth,
                                           Element::Air};
static constexpr int veinCell = 36;

static Element ancientElement(std::uint64_t seed, Tile tile) {
    const bool flipped = hashOf(seed, 0, 0, 31) % 2U == 1U;
    const bool west = tile.col < 0;
    return west != flipped ? Element::Fire : Element::Water;
}

static Element veinElement(std::uint64_t seed, Tile tile) {
    const int cellCol = floorDiv(tile.col, veinCell);
    const int cellRow = floorDiv(tile.row, veinCell);
    Element best = Element::Fire;
    float bestDist = 1e9F;
    for (int dRow = -1; dRow <= 1; ++dRow) {
        for (int dCol = -1; dCol <= 1; ++dCol) {
            const int col = cellCol + dCol;
            const int row = cellRow + dRow;
            const float seedCol = (static_cast<float>(col) + unitHash(seed, col, row, 41)) *
                                  static_cast<float>(veinCell);
            const float seedRow = (static_cast<float>(row) + unitHash(seed, col, row, 42)) *
                                  static_cast<float>(veinCell);
            const float dist = std::hypot(seedCol - static_cast<float>(tile.col),
                                          seedRow - static_cast<float>(tile.row));
            if (dist < bestDist) {
                bestDist = dist;
                best = baseElements[hashOf(seed, col, row, 43) % 4U];
            }
        }
    }
    return best;
}

static Element seededLeylineElement(std::uint64_t seed, Tile tile) {
    return ancientLeyline(tile) ? ancientElement(seed, tile) : veinElement(seed, tile);
}

std::optional<Element> leylineElement(const World& world, Tile tile) {
    if (terrainAt(world, tile) != Terrain::Leyline) {
        return std::nullopt;
    }
    return seededLeylineElement(world.seed, tile);
}

std::optional<Element> nodePartner(const World& world, Tile tile) {
    const std::optional<Element> own = leylineElement(world, tile);
    if (!own) {
        return std::nullopt;
    }
    for (int i = 0; i < 9; ++i) {
        const Tile near{tile.col + i % 3 - 1, tile.row + i / 3 - 1};
        const std::optional<Element> other = leylineElement(world, near);
        if (other && *other != *own) {
            return other;
        }
    }
    return std::nullopt;
}

bool leylineNode(const World& world, Tile tile) {
    return nodePartner(world, tile).has_value();
}

Element wellElement(const World& world, Tile tile, int produced) {
    const Element own = leylineElement(world, tile).value_or(Element::Raw);
    const std::optional<Element> partner = nodePartner(world, tile);
    return partner && produced % 2 == 1 ? *partner : own;
}

int wellPeriodAt(const World& world, Tile tile) {
    return leylineNode(world, tile) ? nodeWellPeriod : wellPeriod;
}

Terrain terrainAt(const World& world, Tile tile) {
    const auto edit = world.terrainEdits.find(tile);
    return edit == world.terrainEdits.end() ? baseTerrain(world.seed, tile) : edit->second;
}

bool walkable(const World& world, Tile tile) {
    return terrainAt(world, tile) != Terrain::Void && !isWall(world, tile);
}

static Relic pickRelic(std::uint64_t hash, float dist) {
    using enum Relic;
    constexpr Relic near[] = {Water, Amplify, Merge, Water, Amplify, Air};
    constexpr Relic middle[] = {Air, Filter, Delay, Merge, Water, Invert};
    constexpr Relic far[] = {Invert, Portal, Air, Delay, Filter, Portal};
    const auto index = static_cast<std::size_t>(hash % 6U);
    if (dist < 70.0F) {
        return near[index];
    }
    return dist < 150.0F ? middle[index] : far[index];
}

Relic relicAt(const World& world, Tile tile) {
    const int cellCol = floorDiv(tile.col, relicCell);
    const int cellRow = floorDiv(tile.row, relicCell);
    const std::uint64_t hash = hashOf(world.seed, cellCol, cellRow, 77);
    const int offsetCol = static_cast<int>(hash % relicCell);
    const int offsetRow = static_cast<int>((hash / relicCell) % relicCell);
    const bool chosen =
        tile.col == cellCol * relicCell + offsetCol && tile.row == cellRow * relicCell + offsetRow;
    const float dist = std::hypot(static_cast<float>(tile.col), static_cast<float>(tile.row));
    if (!chosen || dist < 9.0F || (hash >> 20U) % 100U > 60U) {
        return Relic::None;
    }
    if (terrainAt(world, tile) == Terrain::Void || world.takenRelics.contains(tile)) {
        return Relic::None;
    }
    return pickRelic(hash >> 32U, dist);
}

const Structure* structureAt(const World& world, Tile tile) {
    const auto found = world.structures.find(tile);
    return found == world.structures.end() ? nullptr : &found->second;
}

float structureMaxHp(Kind kind) {
    constexpr float table[] = {20, 60, 50, 80, 120, 50, 100, 360, 400};
    return table[static_cast<int>(kind)];
}

float beaconRadius(float energy) {
    return 3.0F + std::min(11.0F, std::sqrt(std::max(energy, 0.0F)) * 0.7F);
}

static float sourceRadius(const World& world, const Structure& structure) {
    switch (structure.kind) {
    case Kind::Heart:
        return heartRadius(world.heartLevel);
    case Kind::Beacon:
        return beaconRadius(structure.energy);
    case Kind::Well:
    case Kind::Tower:
        return 2.2F;
    case Kind::Portal:
        return 2.5F;
    default:
        return 0.0F;
    }
}

static float falloff(float radius, float dist) {
    return std::clamp((radius - dist) / 2.0F, 0.0F, 1.0F);
}

std::vector<LightSource> lightSources(const World& world) {
    std::vector<LightSource> sources;
    if (!playerDead(world)) {
        sources.push_back({world.player, 4.5F});
    }
    for (const auto& [tile, structure] : world.structures) {
        const float radius = sourceRadius(world, structure);
        if (radius > 0.0F) {
            sources.push_back({tileCenter(tile), radius});
        }
    }
    return sources;
}

float lightFrom(const std::vector<LightSource>& sources, Vec pos) {
    float light = 0.0F;
    for (const LightSource& source : sources) {
        const float reach = source.radius + 0.5F;
        if (std::abs(pos.px - source.pos.px) > reach || std::abs(pos.py - source.pos.py) > reach) {
            continue;
        }
        light = std::max(light, falloff(source.radius, distance(pos, source.pos)));
    }
    return light;
}

float lightAt(const World& world, Vec pos) {
    return lightFrom(lightSources(world), pos);
}

bool canPlace(const World& world, const Placement& placement) {
    const Terrain terrain = terrainAt(world, placement.tile);
    if (terrain == Terrain::Void || !kindAvailable(world, placement.kind)) {
        return false;
    }
    if (world.essence < placementCost(world, placement)) {
        return false;
    }
    if (placement.kind == Kind::Well && terrain != Terrain::Leyline) {
        return false;
    }
    if (placement.kind == Kind::Wall && tileAt(world.player) == placement.tile) {
        return false;
    }
    const Structure* existing = structureAt(world, placement.tile);
    if (existing != nullptr && !(existing->kind == Kind::Path && placement.kind == Kind::Path)) {
        return false;
    }
    return lightAt(world, tileCenter(placement.tile)) > 0.05F;
}

Rules rulesFor(Difficulty difficulty) {
    switch (difficulty) {
    case Difficulty::Easy:
        return {0.7F, 0.7F, 0.6F, 0.85F, 3 * 60 * ticksPerSecond, 75 * ticksPerSecond};
    case Difficulty::Hard:
        return {1.4F, 1.4F, 1.5F, 1.15F, 90 * ticksPerSecond, 45 * ticksPerSecond};
    default:
        return {1.0F, 1.0F, 1.0F, 1.0F, firstPulse, pulsePeriod};
    }
}

bool playerDead(const World& world) {
    return world.playerHp <= 0.0F;
}

int pulsePeriodOf(const World& world) {
    return rulesFor(world.difficulty).pulsePeriod;
}

int firstPulseOf(const World& world) {
    return rulesFor(world.difficulty).firstPulse;
}

int ticksToPulse(const World& world) {
    const int first = firstPulseOf(world);
    const int period = pulsePeriodOf(world);
    if (world.tick < first) {
        return static_cast<int>(first - world.tick);
    }
    return period - static_cast<int>((world.tick - first) % period);
}

Vec spawnPosition(std::uint64_t seed) {
    const std::optional<Tile> spawn = searchRings(
        {0, 0}, 40, [seed](Tile tile) { return baseTerrain(seed, tile) == Terrain::Ground; });
    return tileCenter(spawn.value_or(Tile{0, 0}));
}

static bool touchesLeyline(std::uint64_t seed, Tile tile, std::optional<Element> element) {
    return std::ranges::any_of(allDirs, [&](Dir dir) {
        const Tile near = neighbor(tile, dir);
        if (baseTerrain(seed, near) != Terrain::Leyline) {
            return false;
        }
        return !element || seededLeylineElement(seed, near) == *element;
    });
}

static Tile heartSite(std::uint64_t seed, Tile spawn, Element element) {
    const auto site = [seed, spawn](std::optional<Element> wanted) {
        return searchRings(spawn, 14, [&](Tile tile) {
            return tile != spawn && baseTerrain(seed, tile) == Terrain::Ground &&
                   touchesLeyline(seed, tile, wanted);
        });
    };
    const auto fallback = searchRings(spawn, 14, [seed, spawn](Tile tile) {
        return tile != spawn && baseTerrain(seed, tile) == Terrain::Ground;
    });
    return site(element).value_or(site(std::nullopt).value_or(fallback.value_or(spawn)));
}

World newWorld(std::uint64_t seed, Difficulty difficulty) {
    World world;
    world.seed = seed;
    world.difficulty = difficulty;
    world.player = spawnPosition(seed);
    for (const Rune rune : {Rune::Fire, Rune::Earth, Rune::Split}) {
        world.knowledge.runes[static_cast<int>(rune)] = true;
    }
    for (const Kind kind : {Kind::Path, Kind::Well, Kind::Glyph, Kind::Tower, Kind::Beacon,
                            Kind::Grower, Kind::Wall}) {
        world.knowledge.kinds[static_cast<int>(kind)] = true;
    }
    world.recipes[0] = {Rune::Fire};
    world.essence = startingEssence;
    world.demand = demandFor(seed, 1);
    world.heartHome = heartSite(seed, tileAt(world.player), world.demand.element);
    Structure heart;
    heart.kind = Kind::Heart;
    heart.hp = structureMaxHp(Kind::Heart);
    world.structures[world.heartHome] = heart;
    return world;
}

} // namespace ley
