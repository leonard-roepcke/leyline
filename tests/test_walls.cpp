#include <doctest/doctest.h>

#include "app/actions.hpp"
#include "core/walls.hpp"
#include "core/world.hpp"
#include "io/save.hpp"

using namespace ley;

static World openGround() {
    World world = newWorld(5);
    for (int row = -12; row <= 12; ++row) {
        for (int col = -12; col <= 12; ++col) {
            world.terrainEdits[{col, row}] = Terrain::Ground;
        }
    }
    world.player = {0.5F, 0.5F};
    world.structures.clear();
    world.heartTimer = -1000000;
    return world;
}

static World build(World world, Tile tile, Kind kind) {
    Structure structure;
    structure.kind = kind;
    structure.hp = structureMaxHp(kind);
    world.structures[tile] = structure;
    return world;
}

static World wallColumn(World world, int col) {
    for (int row = -3; row <= 3; ++row) {
        world = build(std::move(world), {col, row}, Kind::Wall);
    }
    return world;
}

static World guardedPath() {
    World world = openGround();
    world.player = {-10.5F, -10.5F};
    world = build(std::move(world), {5, 0}, Kind::Path);
    world = wallColumn(std::move(world), 7);
    world.creatures.push_back({{10.5F, 0.5F}, 1.0e6F, 1.0e6F, 0});
    return world;
}

static World runTicks(World world, int ticks) {
    for (int i = 0; i < ticks; ++i) {
        world = step(std::move(world), Input{});
    }
    return world;
}

TEST_CASE("a shadow blocked by a wall bites the wall, not what it guards") {
    World world = runTicks(guardedPath(), 300);
    REQUIRE(world.creatures.size() == 1);
    CHECK(world.creatures.front().pos.px >= 8.0F);
    CHECK(structureAt(world, {5, 0})->hp == structureMaxHp(Kind::Path));
    CHECK(structureAt(world, {7, 0})->hp < structureMaxHp(Kind::Wall));
    for (int i = 0; i < 4000 && isWall(world, {7, 0}); ++i) {
        world = step(std::move(world), Input{});
    }
    REQUIRE(!isWall(world, {7, 0}));
    CHECK(structureAt(world, {5, 0})->hp == structureMaxHp(Kind::Path));
    CHECK(isWall(world, {7, 1}));
    world = runTicks(std::move(world), 400);
    CHECK(world.creatures.front().pos.px < 8.0F);
    CHECK(structureAt(world, {5, 0}) == nullptr);
}

TEST_CASE("shadows ignore walls they are not blocked by") {
    World world = build(openGround(), {3, 3}, Kind::Wall);
    world.player = {-10.5F, -10.5F};
    world.creatures.push_back({{6.5F, 6.5F}, 1.0e6F, 1.0e6F, 0});
    world = runTicks(std::move(world), 300);
    CHECK(structureAt(world, {3, 3})->hp == structureMaxHp(Kind::Wall));
}

TEST_CASE("a glancing shadow slides along a wall") {
    const World world = wallColumn(openGround(), 7);
    const WallStep head = stepPastWalls(world, {8.02F, 0.5F}, {7.98F, 0.52F});
    CHECK(head.wall == Tile{7, 0});
    CHECK(head.pos.px == 8.02F);
    const WallStep glance = stepPastWalls(world, {8.01F, 0.5F}, {7.99F, 1.3F});
    CHECK(!glance.wall);
    CHECK(glance.pos.px == 8.01F);
    CHECK(glance.pos.py == 1.3F);
}

TEST_CASE("wall stroke places a 4-connected line of walls") {
    const Stroke stroke = wallStroke({1, 0}, {3, 2}, Dir::East);
    REQUIRE(stroke.place.size() == 5);
    CHECK(stroke.place.front().tile == Tile{1, 0});
    CHECK(stroke.place.back().tile == Tile{3, 2});
    World world = step(openGround(), Input{{}, stroke.place, {}, {}});
    for (const Placement& placement : stroke.place) {
        CHECK(placement.kind == Kind::Wall);
        CHECK(isWall(world, placement.tile));
    }
    CHECK(strokeOf(Kind::Path, {0, 0}, {2, 0}, Dir::East).place.front().kind == Kind::Path);
}

TEST_CASE("walls are known from the start and block the mage") {
    World world = openGround();
    CHECK(world.knowledge.kinds[static_cast<int>(Kind::Wall)]);
    world = step(std::move(world), Input{{}, {Placement{{0, 0}, Kind::Wall}}, {}, {}});
    CHECK(structureAt(world, {0, 0}) == nullptr);
    world = step(std::move(world), Input{{}, {Placement{{2, 0}, Kind::Wall}}, {}, {}});
    REQUIRE(isWall(world, {2, 0}));
    for (int i = 0; i < 60; ++i) {
        world = step(std::move(world), Input{{1.0F, 0.0F}, {}, {}, {}});
    }
    CHECK(world.player.px < 2.0F);
    CHECK(world.player.px > 1.8F);
}

TEST_CASE("a damaged wall survives a save round trip") {
    World world = wallColumn(openGround(), 4);
    world.structures.at({4, 1}).hp = 17.5F;
    world.structures.at({4, 1}).timer = wallFlashTicks;
    const std::optional<World> loaded = deserialize(serialize(world));
    REQUIRE(loaded.has_value());
    CHECK(loaded->structures == world.structures);
    CHECK(loaded->structures.at({4, 1}).kind == Kind::Wall);
}
