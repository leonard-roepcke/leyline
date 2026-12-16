#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include <doctest/doctest.h>

#include "core/magic.hpp"

using namespace ley;

TEST_CASE("base elements react into compounds") {
    CHECK(react(Element::Fire, Element::Water) == Element::Steam);
    CHECK(react(Element::Water, Element::Fire) == Element::Steam);
    CHECK(react(Element::Earth, Element::Fire) == Element::Magma);
    CHECK(react(Element::Air, Element::Fire) == Element::Lightning);
    CHECK(react(Element::Water, Element::Earth) == Element::Life);
    CHECK(react(Element::Water, Element::Air) == Element::Ice);
    CHECK(react(Element::Earth, Element::Air) == Element::Crystal);
    CHECK(react(Element::Raw, Element::Fire) == Element::Fire);
    CHECK(react(Element::Steam, Element::Fire) == Element::Steam);
}

TEST_CASE("invert is its own inverse") {
    for (int i = 0; i < elementCount; ++i) {
        const auto element = static_cast<Element>(i);
        CHECK(invert(invert(element)) == element);
    }
    CHECK(invert(Element::Fire) == Element::Water);
}

TEST_CASE("split then infuse gives two fire orbs") {
    const Recipe recipe{Rune::Split, Rune::Fire};
    const std::vector<Orb> result = applyRecipe(recipe, {{Element::Raw, 4}});
    REQUIRE(result.size() == 2);
    CHECK(result[0] == Orb{Element::Fire, 2});
    CHECK(result[1] == Orb{Element::Fire, 2});
}

TEST_CASE("merge combines elements and power") {
    const std::vector<Orb> result =
        applyRune(Rune::Merge, {{Element::Fire, 4}, {Element::Water, 6}});
    REQUIRE(result.size() == 1);
    CHECK(result[0] == Orb{Element::Steam, 10});
}

TEST_CASE("amplify doubles power up to the cap") {
    CHECK(applyRune(Rune::Amplify, {{Element::Fire, 4}})[0].power == 8);
    CHECK(applyRune(Rune::Amplify, {{Element::Fire, 50}})[0].power == maxPower);
}

TEST_CASE("filter drops raw orbs") {
    const auto result = applyRune(Rune::Filter, {{Element::Raw, 4}, {Element::Ice, 4}});
    REQUIRE(result.size() == 1);
    CHECK(result[0].element == Element::Ice);
}

TEST_CASE("split never creates zero power orbs") {
    const auto result = applyRune(Rune::Split, {{Element::Fire, 1}});
    REQUIRE(result.size() == 1);
    CHECK(result[0].power == 1);
}

TEST_CASE("recipe arity and preview") {
    const Recipe merging{Rune::Fire, Rune::Merge};
    CHECK(recipeArity(merging) == 2);
    CHECK(previewRecipe(merging) == std::vector<Orb>{{Element::Fire, 8}});
    CHECK(recipeTicks(Recipe{}) < recipeTicks(Recipe{Rune::Amplify}));
}
