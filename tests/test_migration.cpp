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
