#include <doctest/doctest.h>

#include <algorithm>
#include <string>

#include "core/world.hpp"

using namespace ley;

namespace {

struct Outcome {
    int wave = 0;
    int shardsLost = 0;
    int structuresLost = 0;
    int gameOverWave = 0;
    int towers = 0;
    int essence = 0;
};

bool freeGround(const World& world, Tile tile) {
    return terrainAt(world, tile) == Terrain::Ground && structureAt(world, tile) == nullptr;
}

std::optional<Tile> groundBeside(const World& world, Tile tile) {
    for (const Dir dir : allDirs) {
        const Tile near = neighbor(tile, dir);
        if (freeGround(world, near) && canPlace(world, Placement{near, Kind::Tower})) {
            return near;
        }
    }
    return std::nullopt;
}

std::optional<Tile> defenseSite(const World& world) {
    return searchRings(world.heartHome, 10, [&world](Tile tile) {
        return canPlace(world, Placement{tile, Kind::Well}) && groundBeside(world, tile);
    });
}

std::vector<Placement> nextBuild(const World& world) {
    const std::vector<Placement> plan = starterBlueprint(world);
    std::vector<Placement> build;
    for (const Placement& part : plan) {
        if (!placementBuilt(world, part) && structureAt(world, part.tile) == nullptr) {
            build.push_back(part);
        }
    }
    if (!build.empty() || world.essence < costOf(Kind::Well) + costOf(Kind::Tower)) {
        return build;
    }
    const std::optional<Tile> well = defenseSite(world);
    if (!well) {
        return build;
    }
    build.push_back({*well, Kind::Well});
    build.push_back({*groundBeside(world, *well), Kind::Tower});
    return build;
}

Outcome tally(Outcome outcome, const World& world) {
    for (const Event& event : world.events) {
        outcome.shardsLost += event.kind == EventKind::HeartShattered ? 1 : 0;
        outcome.structuresLost += event.kind == EventKind::Destroyed ? 1 : 0;
        if (event.kind == EventKind::GameOver) {
            outcome.gameOverWave = world.wave;
        }
    }
    outcome.wave = world.wave;
    outcome.essence = world.essence;
    return outcome;
}

Input scriptedInput(const World& world) {
    Input input;
    input.respawn = playerDead(world);
    if (world.tick % (2 * ticksPerSecond) == 0) {
        input.place = nextBuild(world);
    }
    return input;
}

Outcome playUntil(std::uint64_t seed, Difficulty difficulty, int waves) {
    World world = newWorld(seed, difficulty);
    Outcome outcome;
    const std::int64_t end =
        firstPulseOf(world) + static_cast<std::int64_t>(waves) * pulsePeriodOf(world) - 1;
    while (world.tick < end && !gameOver(world)) {
        world = step(std::move(world), scriptedInput(world));
        outcome = tally(outcome, world);
    }
    outcome.towers = static_cast<int>(std::ranges::count_if(
        world.structures, [](const auto& entry) { return entry.second.kind == Kind::Tower; }));
    return outcome;
}

std::string describe(const char* name, const Outcome& outcome) {
    return std::string(name) + ": wave " + std::to_string(outcome.wave) + ", shards lost " +
           std::to_string(outcome.shardsLost) + ", structures lost " +
           std::to_string(outcome.structuresLost) + ", game over at wave " +
           std::to_string(outcome.gameOverWave) + ", towers " + std::to_string(outcome.towers);
}

} // namespace

TEST_CASE("difficulty playtest: easy is relaxed, normal bites, hard overwhelms") {
    for (const std::uint64_t seed : {1U, 2U, 3U}) {
        const Outcome easy = playUntil(seed, Difficulty::Easy, 10);
        const Outcome normal = playUntil(seed, Difficulty::Normal, 10);
        const Outcome hard = playUntil(seed, Difficulty::Hard, 8);
        INFO("seed " << seed);
        INFO(describe("easy", easy));
        INFO(describe("normal", normal));
        INFO(describe("hard", hard));
        CHECK(easy.wave == 10);
        CHECK(easy.shardsLost == 0);
        CHECK(normal.shardsLost + normal.structuresLost > easy.shardsLost + easy.structuresLost);
        CHECK((normal.shardsLost > 0 || normal.structuresLost >= 3));
        CHECK(normal.gameOverWave == 0);
        CHECK((hard.gameOverWave > 0 || hard.structuresLost >= 10));
        CHECK((hard.gameOverWave == 0 || hard.gameOverWave >= 3));
    }
}
