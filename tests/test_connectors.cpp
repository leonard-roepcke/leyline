#include <doctest/doctest.h>

#include <chrono>
#include <cstdlib>

#include "core/connectors.hpp"
#include "core/systems.hpp"

using namespace ley;

static World flatWorld() {
    World world = newWorld(42);
    for (int row = -30; row <= 30; ++row) {
        for (int col = -30; col <= 30; ++col) {
            world.terrainEdits[{col, row}] = Terrain::Ground;
        }
    }
    world.terrainEdits[{0, 0}] = Terrain::Leyline;
    world.player = {-20.5F, -20.5F};
    world.knowledge.runes.fill(true);
    world.knowledge.kinds.fill(true);
    world.structures.clear();
    world.heartTimer = -1000000;
    return world;
}

static World put(World world, Tile tile, Kind kind, int slot = 0) {
    Structure structure;
    structure.kind = kind;
    structure.slot = slot;
    structure.hp = structureMaxHp(kind);
    world.structures[tile] = structure;
    return world;
}

static World line(World world, Tile from, Tile to) {
    const int stepCol = to.col > from.col ? 1 : to.col < from.col ? -1 : 0;
    const int stepRow = to.row > from.row ? 1 : to.row < from.row ? -1 : 0;
    for (Tile tile = from;; tile = {tile.col + stepCol, tile.row + stepRow}) {
        world = put(std::move(world), tile, Kind::Path);
        if (tile == to) {
            return world;
        }
    }
}

static World run(World world, int ticks) {
    for (int i = 0; i < ticks; ++i) {
        world = step(std::move(world), Input{});
    }
    return world;
}

static std::size_t loaded(const World& world, Tile tile) {
    return structureAt(world, tile)->inputs.size();
}

TEST_CASE("a junction splits orbs evenly between two branches") {
    World world = put(flatWorld(), {0, 0}, Kind::Well);
    world = line(std::move(world), {1, 0}, {3, 0});
    world = line(std::move(world), {3, -1}, {3, -2});
    world = line(std::move(world), {3, 1}, {3, 2});
    world = put(std::move(world), {3, -3}, Kind::Tower);
    world = put(std::move(world), {3, 3}, Kind::Tower);
    world = run(std::move(world), 400);
    const std::size_t north = loaded(world, {3, -3});
    const std::size_t south = loaded(world, {3, 3});
    CHECK(north >= 3);
    CHECK(south >= 3);
    CHECK(std::abs(static_cast<int>(north) - static_cast<int>(south)) <= 1);
}

TEST_CASE("orbs turn at a junction toward the consumer and skip dead ends") {
    World world = put(flatWorld(), {0, 0}, Kind::Well);
    world = line(std::move(world), {1, 0}, {5, 0});
    world = line(std::move(world), {2, 1}, {2, 3});
    world = put(std::move(world), {2, 4}, Kind::Tower);
    bool strayed = false;
    for (int i = 0; i < 400; ++i) {
        world = step(std::move(world), Input{});
        for (const MovingOrb& moving : world.orbs) {
            strayed = strayed || moving.tile.col > 2;
        }
    }
    CHECK(!strayed);
    CHECK(loaded(world, {2, 4}) >= 5);
}

TEST_CASE("orbs wait when every consumer is full and move on when one frees up") {
    World world = put(flatWorld(), {0, 0}, Kind::Well);
    world = line(std::move(world), {1, 0}, {3, 0});
    world = put(std::move(world), {4, 0}, Kind::Tower);
    world = run(std::move(world), 700);
    CHECK(loaded(world, {4, 0}) == 6);
    CHECK(world.orbs.size() == 3);
    world.structures.at({4, 0}).inputs.clear();
    world = run(std::move(world), 80);
    CHECK(loaded(world, {4, 0}) >= 3);
}

TEST_CASE("a well side by side with a tower feeds it and shows the link") {
    World world = put(flatWorld(), {0, 0}, Kind::Well);
    world = put(std::move(world), {1, 0}, Kind::Tower);
    world = run(std::move(world), 200);
    CHECK(loaded(world, {1, 0}) >= 3);
    const std::vector<Link> links = activeLinks(world, *flowTopology(world));
    REQUIRE(links.size() == 1);
    CHECK(links.front().from == Tile{0, 0});
    CHECK(links.front().to == Tile{1, 0});
}

TEST_CASE("a glyph between two networks only emits downstream") {
    World world = put(flatWorld(), {0, 0}, Kind::Well);
    world = put(std::move(world), {1, 0}, Kind::Path);
    world = put(std::move(world), {2, 0}, Kind::Glyph);
    world = put(std::move(world), {3, 0}, Kind::Path);
    world = put(std::move(world), {4, 0}, Kind::Glyph, 1);
    world = put(std::move(world), {5, 0}, Kind::Path);
    world = put(std::move(world), {6, 0}, Kind::Tower);
    const FlowTopology topology = *flowTopology(world);
    CHECK(canFeed(world, topology, {2, 0}, {3, 0}));
    CHECK(!canFeed(world, topology, {2, 0}, {1, 0}));
    CHECK(!canFeed(world, topology, {4, 0}, {3, 0}));
    CHECK(canFeed(world, topology, {4, 0}, {5, 0}));
    world.recipes[1] = {Rune::Fire};
    world = run(std::move(world), 500);
    CHECK(loaded(world, {6, 0}) >= 2);
}

TEST_CASE("two glyphs can merge into one output network") {
    World world = put(flatWorld(), {0, 0}, Kind::Well);
    world = line(std::move(world), {1, 0}, {1, 2});
    world = put(std::move(world), {2, 0}, Kind::Glyph);
    world = put(std::move(world), {2, 2}, Kind::Glyph);
    world = line(std::move(world), {3, 0}, {3, 2});
    world = put(std::move(world), {4, 1}, Kind::Tower);
    const FlowTopology topology = *flowTopology(world);
    CHECK(canFeed(world, topology, {2, 0}, {3, 0}));
    CHECK(canFeed(world, topology, {2, 2}, {3, 2}));
    world = run(std::move(world), 600);
    CHECK(loaded(world, {4, 1}) >= 4);
}

TEST_CASE("walls neither take orbs nor link to connectors") {
    World world = put(flatWorld(), {0, 0}, Kind::Well);
    world = put(std::move(world), {1, 0}, Kind::Wall);
    world = run(std::move(world), 200);
    CHECK(structureAt(world, {1, 0})->inputs.empty());
    CHECK(activeLinks(world, *flowTopology(world)).empty());
}

static World bigNetwork() {
    World world = flatWorld();
    for (int row = -12; row <= 12; ++row) {
        world = line(std::move(world), {-10, row}, {9, row});
        world.terrainEdits[{-11, row}] = Terrain::Leyline;
        world = put(std::move(world), {-11, row}, Kind::Well);
        world = put(std::move(world), {10, row}, Kind::Tower);
    }
    for (int i = 0; i < 300; ++i) {
        const Tile tile{-10 + i % 20, -12 + i / 20};
        world.orbs.push_back({{Element::Fire, 4}, tile, 0.0F});
    }
    return world;
}

TEST_CASE("a network of five hundred connectors steps fast") {
    World world = bigNetwork();
    REQUIRE(world.structures.size() >= 500);
    world = run(std::move(world), 5);
    const auto start = std::chrono::steady_clock::now();
    constexpr int ticks = 60;
    world = run(std::move(world), ticks);
    const auto elapsed = std::chrono::steady_clock::now() - start;
    const double perStep = std::chrono::duration<double, std::milli>(elapsed).count() / ticks;
    MESSAGE("ms per step: " << perStep);
    CHECK(perStep < 2.0);
    CHECK(!world.orbs.empty());
}
