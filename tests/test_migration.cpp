#include <doctest/doctest.h>

#include <fstream>
#include <iterator>
#include <string>

#include "core/world.hpp"
#include "io/save.hpp"

using namespace ley;

static std::vector<std::uint8_t> fixture(const std::string& name) {
    std::ifstream file(std::string(LEYLINE_FIXTURES) + "/" + name, std::ios::binary);
    return {std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>()};
}

TEST_CASE("a save from before the economy loads with a fresh economy and a heart") {
    const std::vector<std::uint8_t> bytes = fixture("legacy_v2.ley");
    REQUIRE(!bytes.empty());
    std::optional<World> loaded = deserialize(bytes);
    REQUIRE(loaded.has_value());
    CHECK(loaded->essence == startingEssence);
    CHECK(loaded->knowledge.kinds.at(static_cast<std::size_t>(Kind::Wall)));
    World world = step(std::move(*loaded), Input{});
    CHECK(heartTile(world).has_value());
    CHECK(deserialize(serialize(world)).has_value());
}

TEST_CASE("a save from the heart economy loads as a life core world with research") {
    const std::vector<std::uint8_t> bytes = fixture("legacy_v3.ley");
    REQUIRE(!bytes.empty());
    std::optional<World> loaded = deserialize(bytes);
    REQUIRE(loaded.has_value());
    CHECK(loaded->difficulty == Difficulty::Hard);
    CHECK(loaded->researchLevel == 3);
    CHECK(loaded->demand == demandFor(loaded->seed, 3));
    CHECK(loaded->heartShards == maxHeartShards(Difficulty::Hard));
    CHECK(loaded->essence >= 240);
    CHECK(loaded->wave == 4);
    CHECK(loaded->creatures.size() == 1);
    CHECK(loaded->knowledge.kinds.at(static_cast<std::size_t>(Kind::Mint)));
    CHECK(loaded->knowledge.kinds.at(static_cast<std::size_t>(Kind::Lab)));
    CHECK(kindAvailable(*loaded, Kind::Condenser));
    REQUIRE(heartTile(*loaded).has_value());
    CHECK(!gameOver(*loaded));
    World world = step(std::move(*loaded), Input{});
    CHECK(deserialize(serialize(world)).has_value());
}

TEST_CASE("migrated worlds can always afford to rebuild a mint") {
    std::optional<World> loaded = deserialize(fixture("legacy_v2.ley"));
    REQUIRE(loaded.has_value());
    CHECK(loaded->essence >= costOf(Kind::Mint) + costOf(Kind::Well));
    CHECK(loaded->heartShards == maxHeartShards(loaded->difficulty));
    CHECK(loaded->researchLevel == 1);
}
