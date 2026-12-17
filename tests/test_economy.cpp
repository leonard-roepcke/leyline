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
    world.heartTimer = -1000000;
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
    world.heartTimer = 0;
    return world;
}

static World placeAt(World world, Tile tile, Kind kind, Element element = Element::Raw) {
    return step(std::move(world),
                Input{{}, {Placement{tile, kind, Dir::East, 0, element}}, {}, {}});
}

static World runFor(World world, int ticks) {
    for (int i = 0; i < ticks; ++i) {
        world = step(std::move(world), Input{});
    }
    return world;
}

static World withStructure(World world, Tile tile, Kind kind, Element tint = Element::Raw) {
    Structure structure;
    structure.kind = kind;
    structure.hp = structureMaxHp(kind);
    structure.tint = tint;
    world.structures[tile] = structure;
    return world;
}

static bool sawEvent(const World& world, EventKind kind) {
    return std::ranges::any_of(world.events,
                               [kind](const Event& event) { return event.kind == kind; });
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

TEST_CASE("placing a connector on a connector is free and changes nothing") {
    World world = openGround();
    world.essence = costOf(Kind::Path);
    world = placeAt(std::move(world), {1, 1}, Kind::Path);
    CHECK(world.essence == 0);
    world = step(std::move(world), Input{{}, {Placement{{1, 1}, Kind::Path, Dir::South, 0}}});
    CHECK(world.essence == 0);
    CHECK(structureAt(world, {1, 1})->dir == Dir::East);
}

TEST_CASE("removing refunds half the cost, destruction refunds nothing") {
    World world = openGround();
    world.essence = 100;
    world = placeAt(std::move(world), {1, 1}, Kind::Tower);
    world = step(std::move(world), Input{{}, {}, {Tile{1, 1}}, {}});
    CHECK(world.essence == 100 - costOf(Kind::Tower) + refundOf(Kind::Tower));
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

TEST_CASE("the heart takes no orbs and pays no essence") {
    World world = withHeart(openGround(), {3, 3});
    world = withStructure(std::move(world), {2, 3}, Kind::Infuser, Element::Fire);
    world.essence = 0;
    world.structures.at({2, 3}).outputs = {{Element::Fire, 4}};
    world = runFor(std::move(world), 200);
    CHECK(world.essence == 0);
    CHECK(structureAt(world, {3, 3})->inputs.empty());
    CHECK(structureAt(world, {2, 3})->outputs.size() == 1);
}

TEST_CASE("research unlocks kinds level by level") {
    World world = openGround();
    world.essence = 1000;
    CHECK(unlockLevel(Kind::Mint) == 1);
    CHECK(unlockLevel(Kind::Lab) == 1);
    CHECK(unlockLevel(Kind::Infuser) == 1);
    CHECK(unlockLevel(Kind::Condenser) < unlockLevel(Kind::Combiner));
    CHECK(unlockLevel(Kind::Combiner) < unlockLevel(Kind::Portal));
    world.researchLevel = 1;
    CHECK(!canPlace(world, Placement{{1, 1}, Kind::Condenser}));
    world.researchLevel = unlockLevel(Kind::Condenser);
    CHECK(canPlace(world, Placement{{1, 1}, Kind::Condenser}));
    CHECK(!canPlace(world, Placement{{1, 1}, Kind::Portal}));
    world.researchLevel = unlockLevel(Kind::Portal);
    CHECK(canPlace(world, Placement{{1, 1}, Kind::Portal}));
    const std::vector<Kind> second = unlockedAt(2);
    CHECK(std::ranges::find(second, Kind::Condenser) != second.end());
    CHECK(unlockedAt(1).size() > 4);
}

TEST_CASE("refined and higher tier orbs are worth more at the mint") {
    CHECK(mintValue({Element::Raw, 4}) == 1);
    CHECK(mintValue({Element::Fire, 4}) == 2);
    CHECK(mintValue({Element::Steam, 4}) == 5);
    CHECK(mintValue({Element::Raw, tierPower(LeylineTier::Red)}) == 4);
    CHECK(mintValue({Element::Raw, tierPower(LeylineTier::Gold)}) == 16);
    CHECK(mintValue({Element::Steam, 4}) > 2 * mintValue({Element::Fire, 4}));
    CHECK(mintValue({Element::Raw, 12}) > 3 * mintValue({Element::Raw, 4}));
    CHECK(orbTier({Element::Raw, 4}) == LeylineTier::Blue);
    CHECK(orbTier({Element::Raw, 12}) == LeylineTier::Red);
    CHECK(orbTier({Element::Raw, 40}) == LeylineTier::Gold);
}

TEST_CASE("research demands start with raw blue and escalate to tiers and compounds") {
    for (std::uint64_t seed = 1; seed <= 10; ++seed) {
        const Demand first = demandFor(seed, 1);
        CHECK(first.element == Element::Raw);
        CHECK(first.tier == LeylineTier::Blue);
        const Demand second = demandFor(seed, 2);
        CHECK((second.element == Element::Fire || second.element == Element::Water));
        CHECK(demandFor(seed, 3).tier == LeylineTier::Red);
        CHECK(isCompound(demandFor(seed, 4).element));
        CHECK(demandFor(seed, 6).tier == LeylineTier::Gold);
        CHECK(demandFor(seed, 9) == demandFor(seed, 9));
        CHECK(demandFor(seed, 20).needed > 0);
    }
    const Demand red{Element::Raw, LeylineTier::Red, 10, 0};
    CHECK(demandCredit(red, {Element::Raw, 4}) == 0);
    CHECK(demandCredit(red, {Element::Raw, 12}) == 1);
    CHECK(demandCredit(red, {Element::Raw, 36}) == 4);
    CHECK(demandCredit(red, {Element::Fire, 12}) == 0);
}

TEST_CASE("a lab completes research and unlocks the next tier of buildings") {
    World world = withStructure(withHeart(openGround(), {3, 3}), {6, 6}, Kind::Lab);
    world.essence = 0;
    world.demand = {Element::Fire, LeylineTier::Blue, 2, 0};
    world.structures.at({6, 6}).inputs = {
        {Element::Water, 4}, {Element::Fire, 4}, {Element::Fire, 4}};
    world.structures.at({3, 3}).hp = 10.0F;
    bool researched = false;
    for (int i = 0; i < 400 && !researched; ++i) {
        world = step(std::move(world), Input{});
        researched = sawEvent(world, EventKind::Researched);
    }
    CHECK(researched);
    CHECK(world.researchLevel == 2);
    CHECK(world.demand == demandFor(world.seed, 2));
    CHECK(world.essence == 0);
    CHECK(structureAt(world, {3, 3})->hp == structureMaxHp(Kind::Heart));
    CHECK(heartRadius(2) > heartRadius(1));
}

TEST_CASE("mints turn orbs into essence; more mints earn more, no mint earns nothing") {
    const auto earn = [](int mints) {
        World world = openGround();
        world.essence = 0;
        for (int i = 0; i < mints; ++i) {
            world = withStructure(std::move(world), {i * 2, 4}, Kind::Mint);
            world.structures.at({i * 2, 4}).inputs.assign(6, Orb{Element::Fire, 4});
        }
        return runFor(std::move(world), mintTicks * 3).essence;
    };
    CHECK(earn(0) == 0);
    CHECK(earn(1) > 0);
    CHECK(earn(2) == 2 * earn(1));
    CHECK(earn(1) <= 4 * mintValue({Element::Fire, 4}));
}

TEST_CASE("a well feeding a mint along a path produces income") {
    World world = openGround();
    world.essence = 200;
    world = placeAt(std::move(world), {0, 0}, Kind::Well);
    world = placeAt(std::move(world), {1, 0}, Kind::Path);
    world = placeAt(std::move(world), {2, 0}, Kind::Mint);
    const int before = world.essence;
    world = runFor(std::move(world), 60 * ticksPerSecond);
    CHECK(world.essence > before + 30);
    CHECK(mintCount(world) == 1);
}

TEST_CASE("a destroyed heart costs a shard and reforms; the last shard ends the game") {
    World world = withHeart(openGround(), {3, 3});
    world.heartShards = 2;
    world.structures.at({3, 3}).hp = -1.0F;
    world = step(std::move(world), Input{});
    CHECK(sawEvent(world, EventKind::HeartShattered));
    CHECK(world.heartShards == 1);
    CHECK(!gameOver(world));
    world = runFor(std::move(world), heartReformTicks + 2);
    REQUIRE(heartTile(world).has_value());
    CHECK(structureAt(world, *heartTile(world))->hp < structureMaxHp(Kind::Heart));
    world.structures.at(*heartTile(world)).hp = -1.0F;
    world = step(std::move(world), Input{});
    CHECK(sawEvent(world, EventKind::GameOver));
    CHECK(gameOver(world));
    const std::int64_t tick = world.tick;
    world = placeAt(std::move(world), {1, 1}, Kind::Path);
    CHECK(structureAt(world, {1, 1}) == nullptr);
    world = runFor(std::move(world), heartReformTicks + 10);
    CHECK(!heartTile(world).has_value());
    CHECK(!sawEvent(world, EventKind::GameOver));
    CHECK(world.tick == tick + heartReformTicks + 11);
}

TEST_CASE("heart shards depend on the difficulty") {
    CHECK(maxHeartShards(Difficulty::Easy) > maxHeartShards(Difficulty::Normal));
    CHECK(maxHeartShards(Difficulty::Normal) > maxHeartShards(Difficulty::Hard));
    CHECK(newWorld(3, Difficulty::Hard).heartShards == maxHeartShards(Difficulty::Hard));
}

TEST_CASE("killing shadows pays a small bounty") {
    World world = openGround();
    world.essence = 0;
    world.wave = 4;
    world.creatures.push_back({{9.5F, 9.5F}, -1.0F, 10.0F, 0});
    world = runFor(std::move(world), 2);
    CHECK(world.creatures.empty());
    CHECK(world.essence == killBounty(CreatureKind::Shade, 4));
    CHECK(killBounty(CreatureKind::Brute, 4) > killBounty(CreatureKind::Shade, 4));
    CHECK(killBounty(CreatureKind::Shade, 4) < 5);
}

TEST_CASE("structures in sanctuary light regenerate, others do not") {
    World world = withHeart(openGround(), {3, 3});
    world.essence = 1000;
    world = placeAt(std::move(world), {4, 3}, Kind::Tower);
    world.structures[{-60, -60}] = Structure{Kind::Path, Dir::East, 0, 5.0F};
    world.structures.at({4, 3}).hp = 10.0F;
    CHECK(inSanctuary(world, {4, 3}));
    CHECK(!inSanctuary(world, {-60, -60}));
    world = runFor(std::move(world), 120);
    CHECK(structureAt(world, {4, 3})->hp > 10.0F);
    CHECK(structureAt(world, {-60, -60})->hp == 5.0F);
}

TEST_CASE("a tower on a leyline makes its own ammo of the leyline tier") {
    World world = openGround();
    world.essence = 1000;
    world = placeAt(std::move(world), {0, 0}, Kind::Tower);
    world = runFor(std::move(world), leylineAmmoPeriod + 2);
    const Structure* tower = structureAt(world, {0, 0});
    REQUIRE(tower->inputs.size() == 1);
    CHECK(tower->inputs.front().power == tierPower(*leylineTier(world, {0, 0})));
    world = placeAt(std::move(world), {2, 2}, Kind::Tower);
    world = runFor(std::move(world), leylineAmmoPeriod * 2);
    CHECK(structureAt(world, {2, 2})->inputs.empty());
}

TEST_CASE("wells produce raw orbs whose power is the leyline tier") {
    World world = openGround();
    world.essence = 1000;
    world = placeAt(std::move(world), {0, 0}, Kind::Well);
    world = runFor(std::move(world), 2);
    const std::optional<LeylineTier> tier = leylineTier(world, {0, 0});
    REQUIRE(tier.has_value());
    REQUIRE(!structureAt(world, {0, 0})->outputs.empty());
    const Orb orb = structureAt(world, {0, 0})->outputs.front();
    CHECK(orb.element == Element::Raw);
    CHECK(orb.power == tierPower(*tier));
    CHECK(!leylineTier(world, {1, 1}).has_value());
    CHECK(tierPower(LeylineTier::Red) == 3 * tierPower(LeylineTier::Blue));
    CHECK(tierPower(LeylineTier::Gold) == 3 * tierPower(LeylineTier::Red));
}

struct TierCount {
    std::array<int, tierCount> tiles{};
    int nearestRed = 1000;
};

static TierCount countTiers(std::uint64_t seed, int reach) {
    const World world = newWorld(seed);
    const Tile spawn = tileAt(world.player);
    TierCount count;
    for (int row = -reach; row <= reach; ++row) {
        for (int col = -reach; col <= reach; ++col) {
            const Tile tile{spawn.col + col, spawn.row + row};
            const std::optional<LeylineTier> tier = leylineTier(world, tile);
            if (!tier) {
                continue;
            }
            count.tiles.at(static_cast<std::size_t>(*tier)) += 1;
            const int far = std::max(std::abs(col), std::abs(row));
            if (*tier == LeylineTier::Red) {
                count.nearestRed = std::min(count.nearestRed, far);
            }
        }
    }
    return count;
}

TEST_CASE("blue leylines are common, red rarer but near, gold very rare and far") {
    std::array<int, tierCount> total{};
    for (std::uint64_t seed = 1; seed <= 30; ++seed) {
        const TierCount count = countTiers(seed, 160);
        INFO("seed " << seed);
        CHECK(count.nearestRed <= 30);
        for (std::size_t i = 0; i < total.size(); ++i) {
            total.at(i) += count.tiles.at(i);
        }
        const TierCount near = countTiers(seed, 40);
        CHECK(near.tiles.at(2) == 0);
    }
    CHECK(total[0] > total[1]);
    CHECK(total[1] > total[2]);
    CHECK(total[2] > 0);
}

TEST_CASE("an infuser adds its element, reacting with elements already there") {
    World world = withStructure(openGround(), {2, 2}, Kind::Infuser, Element::Fire);
    world.structures.at({2, 2}).inputs = {{Element::Raw, 12}};
    world = runFor(std::move(world), 2);
    REQUIRE(!structureAt(world, {2, 2})->outputs.empty());
    CHECK(structureAt(world, {2, 2})->outputs.front() == Orb{Element::Fire, 12});
    world = withStructure(std::move(world), {6, 2}, Kind::Infuser, Element::Water);
    world.structures.at({6, 2}).inputs = {{Element::Fire, 4}};
    world = runFor(std::move(world), 2);
    CHECK(structureAt(world, {6, 2})->outputs.front().element == Element::Steam);
    CHECK(!canPlace(world, Placement{{3, 3}, Kind::Infuser, Dir::East, 0, Element::Raw}));
    CHECK(canPlace(world, Placement{{3, 3}, Kind::Infuser, Dir::East, 0, Element::Air}));
}

TEST_CASE("placing an infuser remembers its element") {
    World world = openGround();
    world.essence = 100;
    world = placeAt(std::move(world), {2, 2}, Kind::Infuser, Element::Earth);
    REQUIRE(structureAt(world, {2, 2}) != nullptr);
    CHECK(structureAt(world, {2, 2})->tint == Element::Earth);
}

TEST_CASE("processing is slow: an infuser takes far longer than a well") {
    CHECK(infuserTicks >= 4 * wellPeriod);
    CHECK(combinerTicks > infuserTicks);
    CHECK(condenserTicks > combinerTicks);
    World world = withStructure(openGround(), {2, 2}, Kind::Infuser, Element::Fire);
    world.structures.at({2, 2}).inputs.assign(4, Orb{Element::Raw, 4});
    world = runFor(std::move(world), infuserTicks + 2);
    CHECK(structureAt(world, {2, 2})->inputs.size() >= 2);
}

TEST_CASE("a combiner fuses two different elements and discards raw orbs") {
    World world = withStructure(openGround(), {2, 2}, Kind::Combiner);
    world.structures.at({2, 2}).inputs = {
        {Element::Raw, 4}, {Element::Fire, 4}, {Element::Fire, 4}, {Element::Earth, 12}};
    world = runFor(std::move(world), 2);
    const Structure* combiner = structureAt(world, {2, 2});
    REQUIRE(combiner->outputs.size() == 1);
    CHECK(combiner->outputs.front() == Orb{Element::Magma, 4});
    CHECK(combiner->inputs == std::vector<Orb>{{Element::Fire, 4}});
}

TEST_CASE("a condenser turns three orbs of a tier into one of the next tier") {
    World world = withStructure(openGround(), {2, 2}, Kind::Condenser);
    world.structures.at({2, 2}).inputs = {
        {Element::Fire, 4}, {Element::Raw, 4}, {Element::Raw, 4}, {Element::Raw, 4}};
    world = runFor(std::move(world), 2);
    const Structure* condenser = structureAt(world, {2, 2});
    REQUIRE(condenser->outputs.size() == 1);
    CHECK(condenser->outputs.front() == Orb{Element::Raw, tierPower(LeylineTier::Red)});
    CHECK(condenser->inputs == std::vector<Orb>{{Element::Fire, 4}});
}

TEST_CASE("a processor hands its output to a connector leading to a consumer") {
    World world = withStructure(openGround(), {2, 2}, Kind::Infuser, Element::Air);
    world = withStructure(std::move(world), {4, 2}, Kind::Tower);
    world.structures.at({2, 2}).inputs = {{Element::Raw, 4}};
    world.structures[{3, 2}] = Structure{Kind::Path, Dir::East, 0, 20.0F};
    world = runFor(std::move(world), 3);
    REQUIRE(world.orbs.size() == 1);
    CHECK(world.orbs.front().orb.element == Element::Air);
}

TEST_CASE("pylons extend the buildable light") {
    World world = openGround();
    world.essence = 1000;
    world.researchLevel = unlockLevel(Kind::Pylon);
    CHECK(!canPlace(world, Placement{{10, 0}, Kind::Path}));
    world = placeAt(std::move(world), {5, 0}, Kind::Pylon);
    CHECK(structureAt(world, {5, 0}) != nullptr);
    CHECK(canPlace(world, Placement{{10, 0}, Kind::Path}));
}

TEST_CASE("build options list infusers for each element and flag locked kinds") {
    const World world = newWorld(5);
    const std::vector<BuildOption> options = buildOptions(world);
    CHECK(options.front().kind == Kind::Path);
    const auto infusers = std::ranges::count_if(
        options, [](const BuildOption& option) { return option.kind == Kind::Infuser; });
    CHECK(infusers == 4);
    CHECK(std::ranges::none_of(
        options, [](const BuildOption& option) { return option.kind == Kind::Glyph; }));
    for (const BuildOption& option : options) {
        CHECK(option.unlocked == kindAvailable(world, option.kind));
        CHECK(option.cost == costOf(option.kind));
    }
}

static World buildAll(World world, const std::vector<Placement>& parts) {
    for (const Placement& part : parts) {
        CHECK(canPlace(world, part));
        world = step(std::move(world), Input{{}, {part}, {}, {}});
    }
    return world;
}

TEST_CASE("the starter blueprint is valid, affordable with a tower, and earns essence") {
    for (std::uint64_t seed = 1; seed <= 60; ++seed) {
        INFO("seed " << seed);
        const World fresh = newWorld(seed);
        const std::vector<Placement> plan = starterBlueprint(fresh);
        REQUIRE(plan.size() >= 4);
        CHECK(plan.front().kind == Kind::Well);
        CHECK(plan.back().kind == Kind::Mint);
        CHECK(plan == starterBlueprint(fresh));
        int cost = costOf(Kind::Tower);
        for (const Placement& part : plan) {
            cost += costOf(part.kind);
        }
        CHECK(cost <= startingEssence);
        CHECK(!blueprintDone(fresh));
        World world = buildAll(fresh, plan);
        CHECK(blueprintDone(world));
        CHECK(std::ranges::all_of(
            plan, [&world](const Placement& part) { return placementBuilt(world, part); }));
        const int before = world.essence;
        world = runFor(std::move(world), 30 * ticksPerSecond);
        CHECK(world.essence > before + 15);
    }
}

TEST_CASE("new fields survive a save round trip and unknown versions are rejected") {
    World world = newWorld(4);
    world.essence = 321;
    world.researchLevel = 3;
    world.demand = {Element::Magma, LeylineTier::Red, 40, 7};
    world.heartTimer = 99;
    world.heartShards = 2;
    const std::vector<std::uint8_t> bytes = serialize(world);
    const std::optional<World> loaded = deserialize(bytes);
    REQUIRE(loaded.has_value());
    CHECK(loaded->essence == 321);
    CHECK(loaded->researchLevel == 3);
    CHECK(loaded->demand == world.demand);
    CHECK(loaded->heartHome == world.heartHome);
    CHECK(loaded->heartTimer == 99);
    CHECK(loaded->heartShards == 2);
    std::vector<std::uint8_t> old = bytes;
    old[3] = 0x39;
    CHECK(!deserialize(old).has_value());
}

TEST_CASE("serialized header holds the economy fields field by field") {
    World bare = newWorld(4);
    bare.structures.clear();
    constexpr std::size_t headerBytes =
        4 + 8 + 8 + 8 + sizeof(Knowledge) + sizeof(std::array<Recipe, glyphSlots>) + 4 + 1 + 4 + 4;
    constexpr std::size_t economyBytes = 4 + 4 + 1 + 1 + 4 + 4 + 8 + 4 + 4;
    constexpr std::size_t emptyCollections = 5 * 4;
    CHECK(sizeof(Knowledge) == runeCount + structureKindCount);
    CHECK(serialize(bare).size() == headerBytes + economyBytes + emptyCollections);
}
