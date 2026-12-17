#pragma once

#include <array>
#include <cstdint>
#include <map>
#include <optional>
#include <set>
#include <vector>

#include "core/geom.hpp"
#include "core/magic.hpp"

namespace ley {

enum class Terrain : std::uint8_t { Void, Ground, Leyline };

enum class Difficulty : std::uint8_t { Easy, Normal, Hard };

enum class CreatureKind : std::uint8_t { Shade, Brute, Wisp };

enum class Kind : std::uint8_t {
    Path,
    Well,
    Glyph,
    Tower,
    Beacon,
    Grower,
    Portal,
    Wall,
    Heart,
    Mint,
    Lab,
    Condenser,
    Infuser,
    Combiner,
    Pylon,
};

inline constexpr int structureKindCount = 15;
inline constexpr int kindCount = structureKindCount;
inline constexpr int legacyKindCount = 8;

enum class LeylineTier : std::uint8_t { Blue, Red, Gold };

inline constexpr int tierCount = 3;
inline constexpr int glyphSlots = 3;

enum class Relic : std::uint8_t {
    None,
    Water,
    Earth,
    Air,
    Amplify,
    Merge,
    Filter,
    Delay,
    Invert,
    Grower,
    Portal,
};

struct Structure {
    Kind kind = Kind::Path;
    Dir dir = Dir::East;
    int slot = 0;
    float hp = 1;
    float energy = 0;
    int timer = 0;
    int robin = 0;
    Element tint = Element::Raw;
    std::vector<Orb> inputs;
    std::vector<Orb> outputs;
    bool operator==(const Structure&) const = default;
};

struct MovingOrb {
    Orb orb;
    Tile tile;
    float progress = 0;
    std::optional<Dir> from;
    std::optional<Dir> heading;
    bool operator==(const MovingOrb&) const = default;
};

struct Creature {
    Vec pos;
    float hp = 10;
    float maxHp = 10;
    int slowTicks = 0;
    CreatureKind kind = CreatureKind::Shade;
    bool operator==(const Creature& other) const {
        return pos.px == other.pos.px && pos.py == other.pos.py && hp == other.hp &&
               maxHp == other.maxHp && slowTicks == other.slowTicks && kind == other.kind;
    }
};

struct Beam {
    Vec from;
    Vec to;
    Element element = Element::Raw;
    int ttl = 0;
};

enum class EventKind : std::uint8_t {
    Placed,
    Removed,
    Discovered,
    Shot,
    Killed,
    Destroyed,
    Pulse,
    Grew,
    Teleported,
    PlayerDied,
    Respawned,
    Chipped,
    Earned,
    LevelUp,
    HeartFormed,
    HeartShattered,
    GameOver,
    Researched,
};

struct Event {
    EventKind kind = EventKind::Placed;
    Vec pos;
    Element element = Element::Raw;
    int value = 0;
};

struct Knowledge {
    std::array<bool, runeCount> runes{};
    std::array<bool, kindCount> kinds{};
    bool operator==(const Knowledge&) const = default;
};

struct Demand {
    Element element = Element::Fire;
    LeylineTier tier = LeylineTier::Blue;
    int needed = 0;
    int delivered = 0;
    bool operator==(const Demand&) const = default;
};

struct World {
    std::uint64_t seed = 1;
    std::int64_t tick = 0;
    Vec player{0.5F, 0.5F};
    std::map<Tile, Terrain> terrainEdits;
    std::set<Tile> takenRelics;
    std::map<Tile, Structure> structures;
    std::vector<MovingOrb> orbs;
    std::vector<Creature> creatures;
    std::vector<Beam> beams;
    std::vector<Event> events;
    Knowledge knowledge;
    std::array<Recipe, glyphSlots> recipes{};
    int wave = 0;
    Difficulty difficulty = Difficulty::Normal;
    float playerHp = 100;
    int deadTicks = 0;
    int essence = 0;
    int researchLevel = 1;
    Demand demand;
    Tile heartHome;
    int heartTimer = 0;
    int heartShards = 3;
};

struct Placement {
    Tile tile;
    Kind kind = Kind::Path;
    Dir dir = Dir::East;
    int slot = 0;
    Element element = Element::Raw;
    bool operator==(const Placement&) const = default;
};

struct RecipeEdit {
    int slot = 0;
    int cell = 0;
    Rune rune = Rune::None;
};

struct Input {
    Vec move;
    std::vector<Placement> place;
    std::vector<Tile> removals;
    std::vector<RecipeEdit> edits;
    bool respawn = false;
};

inline constexpr int ticksPerSecond = 60;
inline constexpr int pulsePeriod = 60 * ticksPerSecond;
inline constexpr int firstPulse = 2 * pulsePeriod;
inline constexpr int wellPeriod = 20;
inline constexpr float growCost = 16.0F;
inline constexpr float portalCharge = 48.0F;
inline constexpr int growReach = 8;
inline constexpr float playerMaxHp = 100.0F;
inline constexpr int startingEssence = 110;
inline constexpr int heartReformTicks = 20 * ticksPerSecond;
inline constexpr int leylineAmmoPeriod = 4 * ticksPerSecond;
inline constexpr float sanctuaryLight = 0.5F;

struct Rules {
    float hpScale;
    float countScale;
    float damageScale;
    float speedScale;
    int firstPulse;
    int pulsePeriod;
    int bruteWave;
    int wispWave;
    float growth;
};

Rules rulesFor(Difficulty difficulty);
bool playerDead(const World& world);
int pulsePeriodOf(const World& world);
int firstPulseOf(const World& world);

struct TowerStats {
    float range;
    float damage;
    int cooldown;
    int slow;
    int chain;
};

TowerStats towerStats(Element element);

World newWorld(std::uint64_t seed, Difficulty difficulty = Difficulty::Normal);
Vec spawnPosition(std::uint64_t seed);
World step(World world, const Input& input);

Terrain baseTerrain(std::uint64_t seed, Tile tile);
Terrain terrainAt(const World& world, Tile tile);
Relic relicAt(const World& world, Tile tile);
bool walkable(const World& world, Tile tile);

const Structure* structureAt(const World& world, Tile tile);
bool canPlace(const World& world, const Placement& placement);
float structureMaxHp(Kind kind);

struct LightSource {
    Vec pos;
    float radius = 0;
};

std::vector<LightSource> lightSources(const World& world);
float lightFrom(const std::vector<LightSource>& sources, Vec pos);
float lightAt(const World& world, Vec pos);
float beaconRadius(float energy);
int ticksToPulse(const World& world);

LeylineTier seededLeylineTier(std::uint64_t seed, Tile tile);
std::optional<LeylineTier> leylineTier(const World& world, Tile tile);
Element wellElement(const World& world, Tile tile, int produced);
int wellPeriodAt(const World& world, Tile tile);
int tierPower(LeylineTier tier);
LeylineTier orbTier(const Orb& orb);
Orb wellOrb(const World& world, Tile tile);
bool isBaseElement(Element element);
bool isCompound(Element element);

inline constexpr int mintTicks = 60;
inline constexpr int labTicks = 45;
inline constexpr int infuserTicks = 120;
inline constexpr int combinerTicks = 180;
inline constexpr int condenserTicks = 300;
inline constexpr float pylonRadius = 8.0F;

struct BuildOption {
    Kind kind = Kind::Path;
    Element element = Element::Raw;
    bool unlocked = false;
    int cost = 0;
};

int costOf(Kind kind);
int refundOf(Kind kind);
int unlockLevel(Kind kind);
bool kindAvailable(const World& world, Kind kind);
int placementCost(const World& world, const Placement& placement);
bool canAfford(const World& world, Kind kind);
int mintValue(const Orb& orb);
int orbValue(const Orb& orb);
bool meetsDemand(const Demand& demand, const Orb& orb);
int demandCredit(const Demand& demand, const Orb& orb);
Demand demandFor(std::uint64_t seed, int level);
std::vector<Kind> unlockedAt(int level);
int killBounty(CreatureKind kind, int wave);
int digestTicks(Kind kind);
std::vector<BuildOption> buildOptions(const World& world);
std::vector<Placement> starterBlueprint(const World& world);
bool placementBuilt(const World& world, const Placement& placement);
bool blueprintDone(const World& world);
int maxHeartShards(Difficulty difficulty);
bool gameOver(const World& world);
int mintCount(const World& world);

std::optional<Tile> heartTile(const World& world);
float heartRadius(int level);
std::vector<LightSource> sanctuarySources(const World& world);
bool inSanctuary(const World& world, Tile tile);
float regenPerTick(Kind kind);

} // namespace ley
