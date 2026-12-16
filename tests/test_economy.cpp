#include <doctest/doctest.h>

#include <algorithm>
#include <set>

#include "core/systems.hpp"
#include "core/world.hpp"
#include "io/save.hpp"

using namespace ley;

static World openGround() {
    World world = newWorld(42);
    for (int row = -12; row <= 12; ++row) {
        for (int col = -12; col <= 12; ++col) {
            world.terrainEdits[{col, row}] = Terrain::Ground;
        }
    }
    world.terrainEdits[{0, 0}] = Terrain::Leyline;
    world.structures.clear();
    world.heartHome = {5, 5};
    world.heartTimer = 0;
    world.player = {0.5F, 0.5F};
    world.knowledge.kinds.fill(true);
    return world;
}

static World withHeart(World world, Tile tile) {
    Structure heart;
    heart.kind = Kind::Heart;
    heart.hp = structureMaxHp(Kind::Heart);
    world.structures[tile] = heart;
    world.heartHome = tile;
    return world;
}

static World placeAt(World world, Tile tile, Kind kind) {
    return step(std::move(world), Input{{}, {Placement{tile, kind, Dir::East, 0}}, {}, {}});
}

static World runFor(World world, int ticks) {
    for (int i = 0; i < ticks; ++i) {
        world = step(std::move(world), Input{});
    }
    return world;
}

TEST_CASE("placing a structure costs essence and fails when it is unaffordable") {
    World world = openGround();
    world.essence = costOf(Kind::Tower) + costOf(Kind::Path);
    world = placeAt(std::move(world), {1, 1}, Kind::Tower);
    CHECK(structureAt(world, {1, 1}) != nullptr);
    CHECK(world.essence == costOf(Kind::Path));
    CHECK(!canAfford(world, Kind::Tower));
    world = placeAt(std::move(world), {2, 1}, Kind::Tower);
    CHECK(structureAt(world, {2, 1}) == nullptr);
    CHECK(world.essence == costOf(Kind::Path));
}

TEST_CASE("re-pointing a path is free") {
    World world = openGround();
    world.essence = costOf(Kind::Path);
    world = placeAt(std::move(world), {1, 1}, Kind::Path);
    CHECK(world.essence == 0);
    world = step(std::move(world), Input{{}, {Placement{{1, 1}, Kind::Path, Dir::South, 0}}});
    CHECK(structureAt(world, {1, 1})->dir == Dir::South);
}

TEST_CASE("removing refunds half the cost, destruction refunds nothing") {
    World world = openGround();
    world.essence = 100;
    world = placeAt(std::move(world), {1, 1}, Kind::Tower);
    world = step(std::move(world), Input{{}, {}, {Tile{1, 1}}, {}});
    CHECK(world.essence == 100 - costOf(Kind::Tower) + refundOf(Kind::Tower));
    CHECK(refundOf(Kind::Tower) == costOf(Kind::Tower) / 2);
    world = placeAt(std::move(world), {2, 2}, Kind::Path);
    const int before = world.essence;
    world.structures.at({2, 2}).hp = 0.01F;
    world.creatures.push_back({{2.5F, 3.0F}, 1000.0F, 1000.0F, 0});
    world = runFor(std::move(world), 30);
    CHECK(structureAt(world, {2, 2}) == nullptr);
    CHECK(world.essence == before);
}

TEST_CASE("the heart cannot be removed or built") {
    World world = withHeart(openGround(), {3, 3});
    world.essence = 100;
    world = step(std::move(world), Input{{}, {}, {Tile{3, 3}}, {}});
    CHECK(heartTile(world) == Tile{3, 3});
    CHECK(world.essence == 100);
    CHECK(!canPlace(world, Placement{{4, 4}, Kind::Heart}));
}

TEST_CASE("some kinds unlock at higher heart levels") {
    World world = openGround();
    world.essence = 1000;
    CHECK(unlockLevel(Kind::Path) == 1);
    CHECK(unlockLevel(Kind::Grower) < unlockLevel(Kind::Portal));
    world.heartLevel = 1;
    CHECK(!canPlace(world, Placement{{1, 1}, Kind::Grower}));
    world.heartLevel = unlockLevel(Kind::Grower);
    CHECK(canPlace(world, Placement{{1, 1}, Kind::Grower}));
    CHECK(!canPlace(world, Placement{{1, 1}, Kind::Portal}));
    world.heartLevel = unlockLevel(Kind::Portal);
    CHECK(canPlace(world, Placement{{1, 1}, Kind::Portal}));
}

TEST_CASE("refined and stronger orbs are worth more essence") {
    CHECK(orbValue({Element::Raw, 4}) == 1);
    CHECK(orbValue({Element::Fire, 4}) == 2);
    CHECK(orbValue({Element::Steam, 4}) == 5);
    CHECK(orbValue({Element::Steam, 8}) == 10);
    CHECK(orbValue({Element::Fire, 1}) * 4 <= orbValue({Element::Fire, 4}));
    World world = openGround();
    world.demand = {Element::Water, 10, 0};
    CHECK(deliveryValue(world, {Element::Water, 4}) == 2 * orbValue({Element::Water, 4}));
    CHECK(deliveryValue(world, {Element::Fire, 4}) == orbValue({Element::Fire, 4}));
}

TEST_CASE("demands start with base elements and escalate to compounds") {
    for (std::uint64_t seed = 1; seed <= 10; ++seed) {
        const Demand first = demandFor(seed, 1);
        const Demand second = demandFor(seed, 2);
        CHECK((first.element == Element::Fire || first.element == Element::Water));
        CHECK((second.element == Element::Fire || second.element == Element::Water));
        CHECK(first.element != second.element);
        CHECK(demandFor(seed, 3).element == Element::Steam);
        CHECK(static_cast<int>(demandFor(seed, 5).element) >= static_cast<int>(Element::Steam));
        CHECK(demandFor(seed, 8).needed > first.needed);
        CHECK(demandFor(seed, 6) == demandFor(seed, 6));
    }
}

TEST_CASE("fulfilling the demand levels the heart up") {
    World world = withHeart(openGround(), {3, 3});
    world.essence = 0;
    world.demand = {Element::Fire, 2, 0};
    world.structures.at({3, 3}).inputs = {{Element::Fire, 4}, {Element::Fire, 4}};
    world.structures.at({3, 3}).hp = 10.0F;
    bool leveled = false;
    for (int i = 0; i < 400 && !leveled; ++i) {
        world = step(std::move(world), Input{});
        for (const Event& event : world.events) {
            leveled = leveled || event.kind == EventKind::LevelUp;
        }
    }
    CHECK(leveled);
    CHECK(world.heartLevel == 2);
    CHECK(world.demand == demandFor(world.seed, 2));
    CHECK(world.essence >= levelBonus(2) + 2 * deliveryValue(openGround(), {Element::Fire, 4}));
    CHECK(structureAt(world, {3, 3})->hp == structureMaxHp(Kind::Heart));
    CHECK(heartRadius(2) > heartRadius(1));
}

TEST_CASE("a destroyed heart reforms after a while") {
    World world = withHeart(openGround(), {3, 3});
    world.structures.at({3, 3}).hp = -1.0F;
    world = runFor(std::move(world), 2);
    CHECK(!heartTile(world).has_value());
    world = runFor(std::move(world), heartReformTicks);
    REQUIRE(heartTile(world).has_value());
    CHECK(structureAt(world, *heartTile(world))->hp < structureMaxHp(Kind::Heart));
}

TEST_CASE("killing shadows pays essence") {
    World world = openGround();
    world.essence = 0;
    world.wave = 3;
    world.creatures.push_back({{9.5F, 9.5F}, -1.0F, 10.0F, 0});
    world = runFor(std::move(world), 2);
    CHECK(world.creatures.empty());
    CHECK(world.essence == killBounty(CreatureKind::Shade, 3));
    CHECK(killBounty(CreatureKind::Brute, 3) > killBounty(CreatureKind::Shade, 3));
}

TEST_CASE("structures in sanctuary light regenerate, others do not") {
    World world = withHeart(openGround(), {3, 3});
    world.essence = 1000;
    world = placeAt(std::move(world), {4, 3}, Kind::Tower);
    world.structures[{-11, -11}] = Structure{Kind::Path, Dir::East, 0, 5.0F};
    world.structures.at({4, 3}).hp = 10.0F;
    CHECK(inSanctuary(world, {4, 3}));
    CHECK(!inSanctuary(world, {-11, -11}));
    world = runFor(std::move(world), 120);
    CHECK(structureAt(world, {4, 3})->hp > 10.0F);
    CHECK(structureAt(world, {-11, -11})->hp == 5.0F);
}

TEST_CASE("a tower on a leyline makes its own ammo of that element") {
    World world = openGround();
    world.essence = 1000;
    world = placeAt(std::move(world), {0, 0}, Kind::Tower);
    world = runFor(std::move(world), leylineAmmoPeriod + 2);
    const Structure* tower = structureAt(world, {0, 0});
    REQUIRE(tower->inputs.size() == 1);
    CHECK(tower->inputs.front().element == leylineElement(world, {0, 0}));
    world = placeAt(std::move(world), {2, 2}, Kind::Tower);
    world = runFor(std::move(world), leylineAmmoPeriod * 2);
    CHECK(structureAt(world, {2, 2})->inputs.empty());
}

TEST_CASE("wells produce the element of their leyline") {
    World world = openGround();
    world.essence = 1000;
    world = placeAt(std::move(world), {0, 0}, Kind::Well);
    world = runFor(std::move(world), 2);
    const std::optional<Element> vein = leylineElement(world, {0, 0});
    REQUIRE(vein.has_value());
    CHECK(vein != Element::Raw);
    REQUIRE(!structureAt(world, {0, 0})->outputs.empty());
    CHECK(structureAt(world, {0, 0})->outputs.front().element == *vein);
    CHECK(!leylineElement(world, {1, 1}).has_value());
}

static std::optional<Tile> findNode(const World& world) {
    return searchRings(tileAt(world.player), 30, [&world](Tile tile) {
        return leylineNode(world, tile) && structureAt(world, tile) == nullptr;
    });
}

TEST_CASE("a well on a leyline node alternates two elements and runs faster") {
    World world = newWorld(5);
    world.essence = 1000;
    const std::optional<Tile> node = findNode(world);
    REQUIRE(node.has_value());
    const std::optional<Element> partner = nodePartner(world, *node);
    REQUIRE(partner.has_value());
    CHECK(wellElement(world, *node, 0) != wellElement(world, *node, 1));
    CHECK(wellElement(world, *node, 1) == *partner);
    CHECK(wellPeriodAt(world, *node) < wellPeriod);
}

TEST_CASE("every start has two leyline elements and the heart beside a leyline") {
    for (std::uint64_t seed = 1; seed <= 20; ++seed) {
        const World world = newWorld(seed);
        const Tile spawn = tileAt(world.player);
        std::set<Element> elements;
        for (int row = -25; row <= 25; ++row) {
            for (int col = -25; col <= 25; ++col) {
                const auto element = leylineElement(world, {spawn.col + col, spawn.row + row});
                if (element) {
                    elements.insert(*element);
                }
            }
        }
        CHECK(elements.size() >= 2);
        REQUIRE(heartTile(world).has_value());
        CHECK(world.essence == startingEssence);
        const bool besideDemand = std::ranges::any_of(allDirs, [&world](Dir dir) {
            return leylineElement(world, neighbor(world.heartHome, dir)) == world.demand.element;
        });
        CHECK(besideDemand);
    }
}

TEST_CASE("whole leylines share an element") {
    const World world = newWorld(9);
    int same = 0;
    int total = 0;
    for (int row = -60; row <= 60; ++row) {
        for (int col = -60; col <= 60; ++col) {
            const auto here = leylineElement(world, {col, row});
            const auto east = leylineElement(world, {col + 1, row});
            if (here && east) {
                total += 1;
                same += *here == *east ? 1 : 0;
            }
        }
    }
    REQUIRE(total > 20);
    CHECK(same * 10 > total * 8);
}

TEST_CASE("new fields survive a save round trip and old saves are rejected") {
    World world = newWorld(4);
    world.essence = 321;
    world.heartLevel = 3;
    world.demand = {Element::Magma, 40, 7};
    world.heartTimer = 99;
    const std::vector<std::uint8_t> bytes = serialize(world);
    const std::optional<World> loaded = deserialize(bytes);
    REQUIRE(loaded.has_value());
    CHECK(loaded->essence == 321);
    CHECK(loaded->heartLevel == 3);
    CHECK(loaded->demand == world.demand);
    CHECK(loaded->heartHome == world.heartHome);
    CHECK(loaded->heartTimer == 99);
    std::vector<std::uint8_t> old = bytes;
    old[3] = 0x32;
    CHECK(!deserialize(old).has_value());
}

TEST_CASE("serialized header holds the economy fields field by field") {
    World bare = newWorld(4);
    bare.structures.clear();
    constexpr std::size_t headerBytes =
        4 + 8 + 8 + 8 + sizeof(Knowledge) + sizeof(std::array<Recipe, glyphSlots>) + 4 + 1 + 4 + 4;
    constexpr std::size_t economyBytes = 4 + 4 + 1 + 4 + 4 + 8 + 4;
    constexpr std::size_t emptyCollections = 5 * 4;
    CHECK(serialize(bare).size() == headerBytes + economyBytes + emptyCollections);
}

static bool freeGround(const World& world, Tile tile) {
    return walkable(world, tile) && structureAt(world, tile) == nullptr;
}

static std::optional<Tile> wellBesideHeart(const World& world) {
    const Tile heart = world.heartHome;
    for (const Dir dir : allDirs) {
        const Tile tile = neighbor(heart, dir);
        if (freeGround(world, tile) && leylineElement(world, tile) == world.demand.element) {
            return tile;
        }
    }
    return std::nullopt;
}

static std::optional<Tile> towerBesideWell(const World& world, Tile well) {
    std::optional<Tile> fallback;
    for (const Dir dir : allDirs) {
        const Tile tile = neighbor(well, dir);
        if (!freeGround(world, tile)) {
            continue;
        }
        if (terrainAt(world, tile) == Terrain::Leyline) {
            return tile;
        }
        fallback = fallback.value_or(tile);
    }
    return fallback;
}

struct Playtest {
    World world;
    std::int64_t firstLevelTick = -1;
    bool heartLost = false;
    int lowestEssence = 0;
};

static Playtest observe(Playtest play) {
    for (const Event& event : play.world.events) {
        if (event.kind == EventKind::LevelUp && play.firstLevelTick < 0) {
            play.firstLevelTick = play.world.tick;
        }
    }
    play.heartLost = play.heartLost || !heartTile(play.world).has_value();
    play.lowestEssence = std::min(play.lowestEssence, play.world.essence);
    return play;
}

static Playtest playEarlyGame(std::uint64_t seed) {
    Playtest play{newWorld(seed, Difficulty::Normal)};
    const std::optional<Tile> well = wellBesideHeart(play.world);
    REQUIRE(well.has_value());
    const std::optional<Tile> tower = towerBesideWell(play.world, *well);
    REQUIRE(tower.has_value());
    const std::vector<Placement> build{{*well, Kind::Well, Dir::East, 0},
                                       {*tower, Kind::Tower, Dir::East, 0}};
    play.world = step(std::move(play.world), Input{{}, build, {}, {}});
    CHECK(structureAt(play.world, *well) != nullptr);
    CHECK(structureAt(play.world, *tower) != nullptr);
    CHECK(play.world.essence == startingEssence - costOf(Kind::Well) - costOf(Kind::Tower));
    play.lowestEssence = play.world.essence;
    const std::int64_t end = firstPulse + pulsePeriod + 45 * ticksPerSecond;
    while (play.world.tick < end) {
        play.world = step(std::move(play.world), Input{});
        play = observe(std::move(play));
    }
    return play;
}

TEST_CASE("early game playtest: a well into the heart and one tower thrive") {
    for (const std::uint64_t seed : {1U, 2U, 3U, 5U, 8U, 13U}) {
        const Playtest play = playEarlyGame(seed);
        MESSAGE("seed " << seed << " level tick " << play.firstLevelTick << " essence "
                        << play.world.essence << " level " << play.world.heartLevel);
        CHECK(play.world.wave == 2);
        CHECK(!play.heartLost);
        CHECK(play.firstLevelTick > 0);
        CHECK(play.firstLevelTick < 3 * 60 * ticksPerSecond);
        CHECK(play.world.heartLevel >= 2);
        CHECK(play.world.essence > startingEssence + 100);
        CHECK(play.world.creatures.size() < 3);
    }
}
