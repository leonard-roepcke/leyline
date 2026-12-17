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

static constexpr int veinCell = 36;

static Vec cellSeed(std::uint64_t seed, int col, int row) {
    return {(static_cast<float>(col) + unitHash(seed, col, row, 41)) * static_cast<float>(veinCell),
            (static_cast<float>(row) + unitHash(seed, col, row, 42)) *
                static_cast<float>(veinCell)};
}

static LeylineTier cellTier(std::uint64_t seed, int col, int row) {
    const Vec point = cellSeed(seed, col, row);
    const float reach = std::hypot(point.px, point.py);
    const std::uint64_t pick = hashOf(seed, col, row, 43) % 100U;
    if (reach > 100.0F && pick < 20U) {
        return LeylineTier::Gold;
    }
    const bool homeCell = col == 0 && row == 0;
    return homeCell || pick < 30U ? LeylineTier::Red : LeylineTier::Blue;
}

LeylineTier seededLeylineTier(std::uint64_t seed, Tile tile) {
    if (ancientLeyline(tile)) {
        const bool east = hashOf(seed, 0, 0, 31) % 2U == 0U;
        const bool redEnd = east ? tile.col >= 5 : tile.col <= -5;
        return redEnd ? LeylineTier::Red : LeylineTier::Blue;
    }
    const int cellCol = floorDiv(tile.col, veinCell);
    const int cellRow = floorDiv(tile.row, veinCell);
    LeylineTier best = LeylineTier::Blue;
    float bestDist = 1e9F;
    for (int i = 0; i < 9; ++i) {
        const int col = cellCol + i % 3 - 1;
        const int row = cellRow + i / 3 - 1;
        const float dist = distance(cellSeed(seed, col, row), tileCenter(tile));
        if (dist < bestDist) {
            bestDist = dist;
            best = cellTier(seed, col, row);
        }
    }
    return best;
}

std::optional<LeylineTier> leylineTier(const World& world, Tile tile) {
    if (terrainAt(world, tile) != Terrain::Leyline) {
        return std::nullopt;
    }
    return seededLeylineTier(world.seed, tile);
}

int tierPower(LeylineTier tier) {
    constexpr int table[] = {4, 12, 36};
    return table[static_cast<int>(tier)];
}

LeylineTier orbTier(const Orb& orb) {
    if (orb.power >= tierPower(LeylineTier::Gold)) {
        return LeylineTier::Gold;
    }
    return orb.power >= tierPower(LeylineTier::Red) ? LeylineTier::Red : LeylineTier::Blue;
}

Element wellElement(const World&, Tile, int) {
    return Element::Raw;
}

int wellPeriodAt(const World& world, Tile tile) {
    constexpr int table[] = {wellPeriod, wellPeriod * 3 / 2, wellPeriod * 2};
    return table[static_cast<int>(leylineTier(world, tile).value_or(LeylineTier::Blue))];
}

Orb wellOrb(const World& world, Tile tile) {
    return {Element::Raw, tierPower(leylineTier(world, tile).value_or(LeylineTier::Blue))};
}

bool isBaseElement(Element element) {
    using enum Element;
    return element == Fire || element == Water || element == Earth || element == Air;
}

bool isCompound(Element element) {
    return static_cast<int>(element) >= static_cast<int>(Element::Steam);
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
    constexpr float table[] = {20, 60, 50, 80, 120, 50, 100, 360, 800, 90, 120, 90, 70, 80, 40};
    return table[static_cast<int>(kind)];
}

float beaconRadius(float energy) {
    return 4.5F + std::min(16.0F, std::sqrt(std::max(energy, 0.0F)) * 1.05F);
}

static float sourceRadius(const World& world, const Structure& structure) {
    switch (structure.kind) {
    case Kind::Heart:
        return heartRadius(world.researchLevel);
    case Kind::Beacon:
        return beaconRadius(structure.energy);
    case Kind::Pylon:
        return pylonRadius;
    case Kind::Well:
    case Kind::Tower:
    case Kind::Mint:
    case Kind::Lab:
        return 3.3F;
    case Kind::Portal:
        return 3.5F;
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
        sources.push_back({world.player, 6.5F});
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
    if (placement.kind == Kind::Infuser && !isBaseElement(placement.element)) {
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
        return {0.6F, 0.6F, 0.5F, 0.85F, 4 * 60 * ticksPerSecond, 90 * ticksPerSecond, 8, 10, 0.8F};
    case Difficulty::Hard:
        return {1.25F, 1.4F, 1.4F, 1.2F, 120 * ticksPerSecond, 40 * ticksPerSecond, 3, 4, 1.25F};
    default:
        return {1.0F, 1.0F, 1.0F, 1.0F, firstPulse, pulsePeriod, 4, 6, 1.0F};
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

static bool nearLeyline(std::uint64_t seed, Tile tile) {
    for (int i = 0; i < 25; ++i) {
        const Tile near{tile.col + i % 5 - 2, tile.row + i / 5 - 2};
        if (baseTerrain(seed, near) == Terrain::Leyline) {
            return true;
        }
    }
    return false;
}

static Tile heartSite(std::uint64_t seed, Tile spawn) {
    const auto site = searchRings(spawn, 14, [seed, spawn](Tile tile) {
        return tile != spawn && baseTerrain(seed, tile) == Terrain::Ground &&
               nearLeyline(seed, tile);
    });
    const auto fallback = searchRings(spawn, 14, [seed, spawn](Tile tile) {
        return tile != spawn && baseTerrain(seed, tile) == Terrain::Ground;
    });
    return site.value_or(fallback.value_or(spawn));
}

World newWorld(std::uint64_t seed, Difficulty difficulty) {
    World world;
    world.seed = seed;
    world.difficulty = difficulty;
    world.player = spawnPosition(seed);
    for (const Rune rune : {Rune::Fire, Rune::Earth, Rune::Split}) {
        world.knowledge.runes[static_cast<int>(rune)] = true;
    }
    for (const Kind kind :
         {Kind::Path, Kind::Well, Kind::Glyph, Kind::Tower, Kind::Beacon, Kind::Grower, Kind::Wall,
          Kind::Mint, Kind::Lab, Kind::Condenser, Kind::Infuser, Kind::Combiner, Kind::Pylon}) {
        world.knowledge.kinds[static_cast<int>(kind)] = true;
    }
    world.recipes[0] = {Rune::Fire};
    world.essence = startingEssence;
    world.demand = demandFor(seed, 1);
    world.heartShards = maxHeartShards(difficulty);
    world.heartHome = heartSite(seed, tileAt(world.player));
    Structure heart;
    heart.kind = Kind::Heart;
    heart.hp = structureMaxHp(Kind::Heart);
    world.structures[world.heartHome] = heart;
    return world;
}

} // namespace ley
