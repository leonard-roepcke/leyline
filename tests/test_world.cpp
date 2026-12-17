#include <doctest/doctest.h>

#include <cstdlib>
#include <set>

#include "core/systems.hpp"
#include "core/world.hpp"
#include "io/save.hpp"

using namespace ley;

static World testWorld() {
    World world = newWorld(42);
    for (int row = -12; row <= 12; ++row) {
        for (int col = -12; col <= 12; ++col) {
            world.terrainEdits[{col, row}] = Terrain::Ground;
        }
    }
    world.terrainEdits[{0, 0}] = Terrain::Leyline;
    world.player = {0.5F, 0.5F};
    world.knowledge.runes.fill(true);
    world.knowledge.kinds.fill(true);
    world.structures.clear();
    world.heartTimer = -1000000;
    world.essence = 100000;
    world.researchLevel = 9;
    return world;
}

static World place(World world, Tile tile, Kind kind, Dir dir = Dir::East, int slot = 0) {
    return step(std::move(world), Input{{}, {Placement{tile, kind, dir, slot}}, {}, {}});
}

static World run(World world, int ticks) {
    for (int i = 0; i < ticks; ++i) {
        world = step(std::move(world), Input{});
    }
    return world;
}

static World wellLine(int length) {
    World world = place(testWorld(), {0, 0}, Kind::Well);
    for (int col = 1; col <= length; ++col) {
        world = place(std::move(world), {col, 0}, Kind::Path);
    }
    return world;
}

TEST_CASE("wells only go on leylines") {
    World world = place(testWorld(), {2, 2}, Kind::Well);
    CHECK(structureAt(world, {2, 2}) == nullptr);
    world = place(std::move(world), {0, 0}, Kind::Well);
    CHECK(structureAt(world, {0, 0}) != nullptr);
}

TEST_CASE("cannot build in darkness") {
    const World world = place(testWorld(), {11, 11}, Kind::Path);
    CHECK(structureAt(world, {11, 11}) == nullptr);
}

static World fill(World world, Tile tile, int count) {
    world.structures.at(tile).inputs.assign(static_cast<std::size_t>(count), Orb{Element::Raw, 1});
    return world;
}

TEST_CASE("orbs back up along connectors when every consumer is full") {
    World world = place(wellLine(3), {4, 0}, Kind::Tower);
    world = fill(std::move(world), {4, 0}, inputCapacity(Kind::Tower));
    world = run(std::move(world), 600);
    CHECK(structureAt(world, {4, 0})->inputs.size() == 6);
    CHECK(world.orbs.size() == 3);
    std::set<Tile> tiles;
    for (const MovingOrb& moving : world.orbs) {
        tiles.insert(moving.tile);
    }
    CHECK(tiles.size() == 3);
}

TEST_CASE("orbs flow into a beacon and raise its energy") {
    World world = wellLine(2);
    world = place(std::move(world), {3, 0}, Kind::Beacon);
    world = run(std::move(world), 400);
    CHECK(structureAt(world, {3, 0})->energy > 10.0F);
}

TEST_CASE("glyph applies its recipe") {
    World world = wellLine(1);
    world.recipes[1] = {Rune::Split, Rune::Fire};
    world = place(std::move(world), {2, 0}, Kind::Glyph, Dir::East, 1);
    world = place(std::move(world), {3, 0}, Kind::Path);
    world = place(std::move(world), {4, 0}, Kind::Path);
    world.structures[{5, 0}] = Structure{Kind::Tower, Dir::East, 0, structureMaxHp(Kind::Tower)};
    world = fill(std::move(world), {5, 0}, inputCapacity(Kind::Tower));
    world = run(std::move(world), 300);
    REQUIRE(!world.orbs.empty());
    bool sawFire = false;
    for (const MovingOrb& moving : world.orbs) {
        if (moving.tile.col >= 3) {
            CHECK(moving.orb == Orb{Element::Fire, wellOrb(world, {0, 0}).power / 2});
            sawFire = true;
        }
    }
    CHECK(sawFire);
}

TEST_CASE("tower fed with orbs kills a creature") {
    World world = wellLine(2);
    world = place(std::move(world), {3, 0}, Kind::Tower);
    world.creatures.push_back({{3.5F, 4.0F}, 6.0F, 6.0F, 0});
    world = run(std::move(world), 200);
    CHECK(world.creatures.empty());
}

TEST_CASE("creatures destroy unprotected structures") {
    World world = place(testWorld(), {2, 0}, Kind::Path);
    world.creatures.push_back({{2.5F, 3.0F}, 1000.0F, 1000.0F, 0});
    world = run(std::move(world), 400);
    CHECK(structureAt(world, {2, 0}) == nullptr);
}

TEST_CASE("darkness pulses spawn a wave") {
    World world = place(testWorld(), {1, 0}, Kind::Path);
    world.tick = firstPulse - 1;
    world = run(std::move(world), 2);
    CHECK(world.wave == 1);
    CHECK(world.creatures.size() == static_cast<std::size_t>(waveSize(1, Difficulty::Normal)));
}

TEST_CASE("relics teach new runes") {
    const Knowledge known = learn(Knowledge{}, Relic::Merge);
    CHECK(known.runes[static_cast<int>(Rune::Merge)]);
    CHECK(learn(Knowledge{}, Relic::Portal).kinds[static_cast<int>(Kind::Portal)]);
}

TEST_CASE("grower turns void into ground") {
    World world = testWorld();
    world.terrainEdits[{1, 0}] = Terrain::Ground;
    world.terrainEdits[{2, 0}] = Terrain::Void;
    world = place(std::move(world), {1, 0}, Kind::Grower);
    world.structures.at({1, 0}).inputs = {{Element::Earth, 16}};
    world = run(std::move(world), 1);
    CHECK(terrainAt(world, {2, 0}) == Terrain::Ground);
}

TEST_CASE("simulation is deterministic") {
    const World first = run(wellLine(4), 300);
    const World second = run(wellLine(4), 300);
    CHECK(serialize(first) == serialize(second));
}

TEST_CASE("save round trip") {
    World world = run(place(wellLine(3), {4, 0}, Kind::Beacon), 120);
    REQUIRE(!world.orbs.empty());
    world.creatures.push_back({{5.0F, 5.0F}, 3.0F, 9.0F, 2});
    const std::optional<World> loaded = deserialize(serialize(world));
    REQUIRE(loaded.has_value());
    CHECK(serialize(*loaded) == serialize(world));
    CHECK(loaded->structures == world.structures);
    CHECK(!deserialize({1, 2, 3}).has_value());
}

TEST_CASE("generated world has a walkable spawn with a leyline nearby") {
    for (std::uint64_t seed = 1; seed <= 20; ++seed) {
        const World world = newWorld(seed);
        CHECK(walkable(world, tileAt(world.player)));
        int leylines = 0;
        for (int row = -20; row <= 20; ++row) {
            for (int col = -20; col <= 20; ++col) {
                leylines += baseTerrain(seed, {col, row}) == Terrain::Leyline ? 1 : 0;
            }
        }
        CHECK(leylines > 3);
    }
}

TEST_CASE("ring search visits every tile of a ring exactly once") {
    for (int radius = 1; radius <= 4; ++radius) {
        std::set<Tile> seen;
        for (int i = 0; i < 8 * radius; ++i) {
            const Tile tile = ringTile({0, 0}, radius, i);
            CHECK(std::max(std::abs(tile.col), std::abs(tile.row)) == radius);
            seen.insert(tile);
        }
        CHECK(seen.size() == static_cast<std::size_t>(8 * radius));
    }
    const auto found =
        searchRings({0, 0}, 5, [](Tile tile) { return tile.col == 3 && tile.row == -2; });
    REQUIRE(found.has_value());
    CHECK(*found == Tile{3, -2});
}

static World walkTo(World world, Vec target) {
    for (int i = 0; i < 2000 && distance(world.player, target) > 0.2F; ++i) {
        const Vec move{target.px - world.player.px, target.py - world.player.py};
        world = step(std::move(world), Input{move, {}, {}, {}});
    }
    return world;
}

static bool buildable(const World& world, Tile tile) {
    return walkable(world, tile) && structureAt(world, tile) == nullptr;
}

static World starterDefense(World world) {
    const std::optional<Tile> well = searchRings(tileAt(world.player), 20, [&world](Tile tile) {
        return terrainAt(world, tile) == Terrain::Leyline && buildable(world, tile) &&
               buildable(world, {tile.col + 1, tile.row}) &&
               buildable(world, {tile.col + 2, tile.row}) &&
               buildable(world, {tile.col + 3, tile.row});
    });
    REQUIRE(well.has_value());
    world = walkTo(std::move(world), tileCenter(neighbor(*well, Dir::East)));
    std::vector<Placement> build{{*well, Kind::Well, Dir::East, 0},
                                 {neighbor(*well, Dir::East), Kind::Path, Dir::East, 0},
                                 {{well->col + 2, well->row}, Kind::Glyph, Dir::East, 0},
                                 {{well->col + 3, well->row}, Kind::Tower, Dir::East, 0}};
    world = step(std::move(world), Input{{}, build, {}, {}});
    return world;
}

TEST_CASE("a fresh start can hold off the first two waves with one fire tower") {
    for (const std::uint64_t seed : {3U, 7U, 11U}) {
        World world = starterDefense(newWorld(seed));
        CHECK(world.structures.size() == 5);
        world.tick = firstPulse - 600;
        world = run(std::move(world), pulsePeriod + 1800);
        CHECK(world.wave == 2);
        CHECK(world.structures.size() >= 4);
        CHECK(heartTile(world).has_value());
        CHECK(world.creatures.size() < 6);
    }
}

TEST_CASE("glyphs feed an adjacent tower without a path") {
    World world = wellLine(1);
    world = place(std::move(world), {2, 0}, Kind::Glyph);
    world = place(std::move(world), {3, 0}, Kind::Tower);
    world = run(std::move(world), 200);
    CHECK(!structureAt(world, {3, 0})->inputs.empty());
}

TEST_CASE("serialization writes fields, not padded structs") {
    World world = testWorld();
    const std::size_t before = serialize(world).size();
    world.orbs.push_back({{Element::Fire, 4}, {1, 0}, 0.5F});
    world.creatures.push_back({{1.0F, 2.0F}, 3.0F, 4.0F, 5});
    constexpr std::size_t movingBytes = 1 + 4 + 8 + 4;
    constexpr std::size_t creatureBytes = 8 + 4 + 4 + 4 + 1;
    CHECK(serialize(world).size() == before + movingBytes + creatureBytes);
}

TEST_CASE("difficulty scales waves and pulse timing") {
    CHECK(waveSize(5, Difficulty::Easy) < waveSize(5, Difficulty::Normal));
    CHECK(waveSize(5, Difficulty::Normal) < waveSize(5, Difficulty::Hard));
    CHECK(waveHp(5, Difficulty::Easy) < waveHp(5, Difficulty::Hard));
    CHECK(rulesFor(Difficulty::Hard).pulsePeriod < rulesFor(Difficulty::Easy).pulsePeriod);
    CHECK(ticksToPulse(newWorld(1, Difficulty::Hard)) <
          ticksToPulse(newWorld(1, Difficulty::Easy)));
}

TEST_CASE("enemies grow stronger and more varied with each wave") {
    for (int wave = 1; wave < 12; ++wave) {
        CHECK(waveHp(wave + 1, Difficulty::Normal) > waveHp(wave, Difficulty::Normal));
        CHECK(waveSize(wave + 1, Difficulty::Normal) >= waveSize(wave, Difficulty::Normal));
    }
    CHECK(waveMember(2, 0) == CreatureKind::Shade);
    CHECK(waveMember(4, 0) == CreatureKind::Brute);
    CHECK(waveMember(6, 1) == CreatureKind::Wisp);
}

TEST_CASE("shadows can kill the mage, who respawns at the nearest beacon") {
    World world = place(testWorld(), {3, 3}, Kind::Beacon);
    world.player = {0.5F, 0.5F};
    world.creatures.push_back({{0.5F, 1.0F}, 1000.0F, 1000.0F, 0, CreatureKind::Brute});
    for (int i = 0; i < 600 && !playerDead(world); ++i) {
        world = step(std::move(world), Input{});
    }
    REQUIRE(playerDead(world));
    world = step(std::move(world), Input{});
    CHECK(world.deadTicks > 0);
    const World frozen = step(world, Input{{1.0F, 0.0F}, {Placement{{1, 1}, Kind::Path}}, {}, {}});
    CHECK(frozen.player.px == world.player.px);
    CHECK(structureAt(frozen, {1, 1}) == nullptr);
    world.creatures.clear();
    world = step(std::move(world), Input{{}, {}, {}, {}, true});
    CHECK(!playerDead(world));
    CHECK(world.playerHp == playerMaxHp);
    CHECK(tileAt(world.player) == Tile{3, 3});
}

TEST_CASE("the mage heals when no shadows are near") {
    World world = testWorld();
    world.playerHp = 50.0F;
    world = run(std::move(world), 100);
    CHECK(world.playerHp > 50.0F);
}

TEST_CASE("respawning banishes nearby shadows so the mage is not killed again at once") {
    World world = testWorld();
    world.playerHp = 0.0F;
    world.creatures.push_back({world.player, 50.0F, 50.0F, 0});
    world.creatures.push_back({{world.player.px + 30.0F, world.player.py}, 50.0F, 50.0F, 0});
    world = step(std::move(world), Input{{}, {}, {}, {}, true});
    CHECK(!playerDead(world));
    CHECK(world.creatures.size() == 1);
    world = run(std::move(world), 180);
    CHECK(!playerDead(world));
}
