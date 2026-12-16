#pragma once

#include <array>
#include <cstdint>
#include <vector>

namespace ley {

enum class Element : std::uint8_t {
    Raw,
    Fire,
    Water,
    Earth,
    Air,
    Steam,
    Magma,
    Lightning,
    Life,
    Ice,
    Crystal,
};

inline constexpr int elementCount = 11;

enum class Rune : std::uint8_t {
    None,
    Fire,
    Water,
    Earth,
    Air,
    Split,
    Merge,
    Amplify,
    Filter,
    Delay,
    Invert,
};

inline constexpr int runeCount = 11;

struct Orb {
    Element element = Element::Raw;
    int power = 4;
    bool operator==(const Orb&) const = default;
};

inline constexpr int maxPower = 64;
inline constexpr int recipeCells = 9;

using Recipe = std::array<Rune, recipeCells>;

Element react(Element first, Element second);
Element invert(Element element);

std::vector<Orb> applyRune(Rune rune, std::vector<Orb> orbs);
std::vector<Orb> applyRecipe(const Recipe& recipe, std::vector<Orb> orbs);
int recipeArity(const Recipe& recipe);
int recipeTicks(const Recipe& recipe);
std::vector<Orb> previewRecipe(const Recipe& recipe);

} // namespace ley
