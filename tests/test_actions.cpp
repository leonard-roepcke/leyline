#include <doctest/doctest.h>

#include <cstdlib>

#include "app/actions.hpp"

using namespace ley;

static World openWorld() {
    World world = newWorld(7);
    for (int row = -6; row <= 6; ++row) {
        for (int col = -6; col <= 6; ++col) {
            world.terrainEdits[{col, row}] = Terrain::Ground;
        }
    }
    world.player = {0.5F, 0.5F};
    world.knowledge.kinds.fill(true);
    world.structures.clear();
    world.heartTimer = -1000000;
    return world;
}

static Input placing(Tile tile) {
    return Input{{}, {Placement{tile, Kind::Path, Dir::East, 0}}, {}, {}};
}

static bool connected(const std::vector<Tile>& tiles, Tile from) {
    Tile previous = from;
    for (const Tile tile : tiles) {
        if (std::abs(tile.col - previous.col) + std::abs(tile.row - previous.row) != 1) {
            return false;
        }
        previous = tile;
    }
    return true;
}

TEST_CASE("tile line is 4-connected and ends at the target") {
    const Tile from{0, 0};
    for (const Tile to : {Tile{5, 2}, Tile{-3, 4}, Tile{0, -6}, Tile{-2, -2}, Tile{7, 0}}) {
        const std::vector<Tile> tiles = tileLine(from, to);
        CHECK(tiles.size() == static_cast<std::size_t>(std::abs(to.col) + std::abs(to.row)));
        CHECK(tiles.back() == to);
        CHECK(connected(tiles, from));
    }
    CHECK(tileLine(from, from).empty());
}

TEST_CASE("belt stroke fills skipped tiles and points along the drag") {
    const Stroke stroke = beltStroke({0, 0}, {3, 0}, Dir::North);
    REQUIRE(stroke.place.size() == 4);
    for (int i = 0; i < 4; ++i) {
        CHECK(stroke.place[static_cast<std::size_t>(i)].tile == Tile{i, 0});
        CHECK(stroke.place[static_cast<std::size_t>(i)].dir == Dir::East);
        CHECK(stroke.place[static_cast<std::size_t>(i)].kind == Kind::Path);
    }
    CHECK(stroke.dir == Dir::East);
}

TEST_CASE("belt stroke re-points the corner tile toward the new tile") {
    World world = step(openWorld(), placing({0, 0}));
    world = step(std::move(world), Input{{}, beltStroke({0, 0}, {1, 0}, Dir::East).place, {}, {}});
    const Stroke turn = beltStroke({1, 0}, {1, 1}, Dir::East);
    CHECK(turn.dir == Dir::South);
    world = step(std::move(world), Input{{}, turn.place, {}, {}});
    CHECK(structureAt(world, {0, 0})->dir == Dir::East);
    CHECK(structureAt(world, {1, 0})->dir == Dir::South);
    CHECK(structureAt(world, {1, 1})->dir == Dir::South);
}

TEST_CASE("actions from frames without a tick are kept until the next tick") {
    Input pending = mergeInput(Input{}, placing({1, 0}));
    pending = mergeInput(std::move(pending), placing({2, 0}));
    pending = mergeInput(std::move(pending), Input{{1.0F, 0.0F}, {}, {}, {}});
    CHECK(pending.move.px == 1.0F);
    const World world = step(openWorld(), pending);
    CHECK(structureAt(world, {1, 0}) != nullptr);
    CHECK(structureAt(world, {2, 0}) != nullptr);
    const Input consumed = withoutActions(pending);
    CHECK(consumed.place.empty());
    CHECK(consumed.move.px == 1.0F);
}

TEST_CASE("a later removal cancels an earlier pending placement on the same tile") {
    Input pending = mergeInput(Input{}, placing({1, 0}));
    pending = mergeInput(std::move(pending), Input{{}, {}, {Tile{1, 0}}, {}});
    CHECK(structureAt(step(openWorld(), pending), {1, 0}) == nullptr);
    pending = mergeInput(std::move(pending), placing({1, 0}));
    CHECK(structureAt(step(openWorld(), pending), {1, 0}) != nullptr);
}

TEST_CASE("several recipe edits in one tick all apply") {
    World world = openWorld();
    world.knowledge.runes.fill(true);
    Input pending = mergeInput(Input{}, Input{{}, {}, {}, {RecipeEdit{0, 0, Rune::Fire}}});
    pending = mergeInput(std::move(pending), Input{{}, {}, {}, {RecipeEdit{0, 1, Rune::Water}}});
    world = step(std::move(world), pending);
    CHECK(world.recipes[0][0] == Rune::Fire);
    CHECK(world.recipes[0][1] == Rune::Water);
}
