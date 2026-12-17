#include <doctest/doctest.h>

#include <cmath>
#include <vector>

#include "render/fx.hpp"
#include "render/terrain_cache.hpp"

using namespace ley;

TEST_CASE("digits split a number most significant first") {
    CHECK(digitsOf(0) == std::vector<int>{0});
    CHECK(digitsOf(7) == std::vector<int>{7});
    CHECK(digitsOf(1205) == std::vector<int>{1, 2, 0, 5});
    CHECK(digitsOf(-4) == std::vector<int>{0});
}

TEST_CASE("seven segment masks light the expected segments") {
    CHECK(segmentMask(8) == 0x7FU);
    CHECK(segmentMask(1) == 0x06U);
    CHECK(segmentMask(0) == 0x3FU);
    CHECK(segmentMask(10) == 0U);
    CHECK(segmentLit(1, 1));
    CHECK(segmentLit(1, 2));
    CHECK_FALSE(segmentLit(1, 0));
    CHECK_FALSE(segmentLit(0, 6));
    CHECK(segmentLit(8, 6));
    CHECK_FALSE(segmentLit(8, 7));
    for (int digit = 0; digit <= 9; ++digit) {
        CHECK(segmentMask(digit) != 0U);
    }
}

TEST_CASE("digit width grows with the count") {
    CHECK(digitsWidth(0, 20.0F) == 0.0F);
    CHECK(digitsWidth(1, 20.0F) == doctest::Approx(10.0F));
    CHECK(digitsWidth(3, 20.0F) > digitsWidth(2, 20.0F));
}

TEST_CASE("the essence counter bumps on gains, drains on spending and settles") {
    Counter counter = startCounter(100);
    CHECK(shownValue(counter) == 100);
    counter = followCounter(counter, 130, 1.0F / 60.0F);
    CHECK(counter.bump == doctest::Approx(1.0F - 3.0F / 60.0F));
    CHECK(counter.shown > 100.0F);
    CHECK(counter.shown < 130.0F);
    for (int i = 0; i < 120; ++i) {
        counter = followCounter(counter, 130, 1.0F / 60.0F);
    }
    CHECK(shownValue(counter) == 130);
    CHECK(counter.bump == 0.0F);
    counter = followCounter(counter, 95, 1.0F / 60.0F);
    CHECK(counter.drain > 0.9F);
    CHECK(counter.bump == 0.0F);
}

TEST_CASE("flourishes spawn from economy events and expire") {
    const std::vector<Event> events{{EventKind::Earned, {1, 1}, Element::Fire},
                                    {EventKind::LevelUp, {1, 1}, Element::Water},
                                    {EventKind::Killed, {4, 4}, Element::Raw},
                                    {EventKind::Shot, {0, 0}, Element::Raw}};
    Flourishes fx = spawnFlourishes({}, events);
    REQUIRE(fx.items.size() == 3);
    CHECK(fx.items[0].kind == FlourishKind::Digest);
    CHECK(fx.items[1].kind == FlourishKind::Nova);
    CHECK(fx.items[2].kind == FlourishKind::Bounty);
    fx = ageFlourishes(std::move(fx), flourishDuration(FlourishKind::Bounty) + 0.01F);
    CHECK(fx.items.size() == 1);
    CHECK(fx.items[0].kind == FlourishKind::Nova);
    fx = ageFlourishes(std::move(fx), 10.0F);
    CHECK(fx.items.empty());
}

TEST_CASE("sparks leave the heart, arrive at the counter and stay ordered") {
    CHECK(sparkProgress(0.0F, 0) == 0.0F);
    CHECK(sparkProgress(5.0F, sparkCount - 1) == 1.0F);
    CHECK(sparkProgress(0.5F, 0) > sparkProgress(0.5F, 3));
    CHECK(sparkProgress(flourishDuration(FlourishKind::Digest), sparkCount - 1) == 1.0F);
    CHECK(sparkProgress(flourishDuration(FlourishKind::Bounty), sparkCount + 1) == 1.0F);
    const Vec from{0, 0};
    const Vec to{100, 50};
    const Vec start = sparkPoint(from, to, 0.0F, 0.3F);
    const Vec end = sparkPoint(from, to, 1.0F, 0.3F);
    CHECK(start.px == doctest::Approx(0.0F));
    CHECK(end.px == doctest::Approx(100.0F));
    CHECK(end.py == doctest::Approx(50.0F));
    const Vec bent = sparkPoint(from, to, 0.5F, 0.3F);
    CHECK(std::abs(bent.py - 25.0F) > 1.0F);
}

TEST_CASE("the heartbeat throbs twice per beat and rests in between") {
    CHECK(heartbeat(0.0F) == doctest::Approx(0.0F));
    CHECK(heartbeat(0.04F) > 0.6F);
    CHECK(heartbeat(0.29F) > 0.35F);
    CHECK(heartbeat(0.29F) < heartbeat(0.05F));
    CHECK(heartbeat(0.9F) == 0.0F);
    CHECK(heartbeat(1.35F) == doctest::Approx(heartbeat(0.05F)));
}

TEST_CASE("heart progress values stay in range") {
    CHECK(orbitRings(0) == 1);
    CHECK(orbitRings(3) == 3);
    CHECK(orbitRings(40) == 6);
    CHECK(reformProgress(0) == 0.0F);
    CHECK(reformProgress(heartReformTicks / 2) == doctest::Approx(0.5F));
    CHECK(reformProgress(heartReformTicks * 3) == 1.0F);
    CHECK(demandProgress({Element::Fire, LeylineTier::Blue, 20, 5}) == doctest::Approx(0.25F));
    CHECK(demandProgress({Element::Fire, LeylineTier::Blue, 0, 5}) == 0.0F);
    CHECK(digestProgress(digestTicks(Kind::Mint), Kind::Mint) == 0.0F);
    CHECK(digestProgress(0, Kind::Mint) == 1.0F);
}

TEST_CASE("compound elements split into their two base parts") {
    const auto [first, second] = elementParts(Element::Steam);
    CHECK(react(first, second) == Element::Steam);
    CHECK(first != second);
    for (const Element compound :
         {Element::Magma, Element::Lightning, Element::Life, Element::Ice, Element::Crystal}) {
        const auto [left, right] = elementParts(compound);
        CHECK(react(left, right) == compound);
    }
    CHECK(elementParts(Element::Fire).first == Element::Fire);
}

struct BakeTally {
    int mismatches = 0;
    int leylines = 0;
};

static BakeTally tallyBake(const World& world, const TerrainCache& cache, int reach) {
    BakeTally tally;
    for (int i = 0; i < (2 * reach + 1) * (2 * reach + 1); ++i) {
        const Tile tile{i % (2 * reach + 1) - reach, i / (2 * reach + 1) - reach};
        const LeyCell cached = cachedLeyline(cache, world, tile);
        tally.mismatches += cached == liveLeyline(world, tile) ? 0 : 1;
        tally.leylines += terrainAt(world, tile) == Terrain::Leyline ? 1 : 0;
    }
    return tally;
}

TEST_CASE("baked leyline cells match the live leyline rules") {
    const World world = newWorld(3);
    const TerrainCache cache = warmTerrain({}, world, {-40, -40}, {40, 40});
    const BakeTally tally = tallyBake(world, cache, 40);
    CHECK(tally.mismatches == 0);
    CHECK(tally.leylines > 0);
}

TEST_CASE("research and heart shattering spawn their own flourishes") {
    const std::vector<Event> events{{EventKind::Researched, {2, 2}, Element::Fire, 3},
                                    {EventKind::HeartShattered, {0, 0}, Element::Raw, 1}};
    const Flourishes fx = spawnFlourishes({}, events);
    REQUIRE(fx.items.size() == 2);
    CHECK(fx.items[0].kind == FlourishKind::Unlock);
    CHECK(fx.items[0].value == 3);
    CHECK(fx.items[1].kind == FlourishKind::Shatter);
}

TEST_CASE("a shattering heart shakes the screen and the shake fades") {
    CHECK(shakeStrength({}) == 0.0F);
    Flourishes fx = spawnFlourishes({}, {{EventKind::HeartShattered, {0, 0}, Element::Raw, 0}});
    const float fresh = shakeStrength(fx);
    CHECK(fresh > 10.0F);
    fx = ageFlourishes(std::move(fx), 0.4F);
    CHECK(shakeStrength(fx) < fresh);
    CHECK(shakeStrength(fx) > 0.0F);
    fx = ageFlourishes(std::move(fx), 0.6F);
    CHECK(shakeStrength(fx) == 0.0F);
}

TEST_CASE("machine cycles report progress, work and starvation") {
    Structure infuser;
    infuser.kind = Kind::Infuser;
    CHECK(machineCycle(infuser).starved);
    CHECK_FALSE(machineCycle(infuser).working);
    infuser.inputs.push_back({Element::Raw, 4});
    CHECK_FALSE(machineCycle(infuser).starved);
    infuser.timer = infuserTicks;
    CHECK(machineCycle(infuser).working);
    CHECK(machineCycle(infuser).progress == doctest::Approx(0.0F));
    infuser.timer = infuserTicks / 2;
    CHECK(machineCycle(infuser).progress == doctest::Approx(0.5F));
}

TEST_CASE("the mint press stamps at the start of a cycle and the flash fades") {
    CHECK(stampLift(0.0F) == 0.0F);
    CHECK(stampLift(1.0F) == 1.0F);
    CHECK(stampLift(0.2F) < stampLift(0.3F));
    CHECK(burstAmount(0.0F) == doctest::Approx(1.0F));
    CHECK(burstAmount(0.1F) < 1.0F);
    CHECK(burstAmount(0.5F) == 0.0F);
}

TEST_CASE("heart shards stay within the difficulty's maximum") {
    World world = newWorld(4, Difficulty::Easy);
    CHECK(filledShards(world) == maxHeartShards(Difficulty::Easy));
    world.heartShards = -2;
    CHECK(filledShards(world) == 0);
    world.heartShards = 99;
    CHECK(filledShards(world) == maxHeartShards(Difficulty::Easy));
}

TEST_CASE("the game over fade completes") {
    CHECK(gameOverProgress(0.0F) == 0.0F);
    CHECK(gameOverProgress(1.5F) == doctest::Approx(0.5F));
    CHECK(gameOverProgress(10.0F) == 1.0F);
}
