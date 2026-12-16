#include "core/magic.hpp"

#include <algorithm>
#include <utility>

namespace ley {

static bool isBase(Element element) {
    return element == Element::Fire || element == Element::Water || element == Element::Earth ||
           element == Element::Air;
}

static Element combineBase(Element first, Element second) {
    const auto [low, high] = std::minmax(first, second);
    using enum Element;
    if (low == Fire) {
        return high == Water ? Steam : high == Earth ? Magma : Lightning;
    }
    if (low == Water) {
        return high == Earth ? Life : Ice;
    }
    return Crystal;
}

Element react(Element first, Element second) {
    if (first == Element::Raw || first == second) {
        return second;
    }
    if (second == Element::Raw) {
        return first;
    }
    if (isBase(first) && isBase(second)) {
        return combineBase(first, second);
    }
    return isBase(first) ? second : first;
}

Element invert(Element element) {
    using enum Element;
    constexpr std::pair<Element, Element> pairs[] = {
        {Fire, Water}, {Earth, Air}, {Steam, Crystal}, {Magma, Ice}, {Lightning, Life}};
    for (const auto& [left, right] : pairs) {
        if (element == left) {
            return right;
        }
        if (element == right) {
            return left;
        }
    }
    return element;
}

static Element runeElement(Rune rune) {
    switch (rune) {
    case Rune::Fire:
        return Element::Fire;
    case Rune::Water:
        return Element::Water;
    case Rune::Earth:
        return Element::Earth;
    default:
        return Element::Air;
    }
}

static std::vector<Orb> splitAll(const std::vector<Orb>& orbs) {
    std::vector<Orb> result;
    for (const Orb& orb : orbs) {
        if (orb.power < 2) {
            result.push_back(orb);
            continue;
        }
        result.push_back({orb.element, orb.power / 2});
        result.push_back({orb.element, orb.power - orb.power / 2});
    }
    return result;
}

static std::vector<Orb> mergeAll(const std::vector<Orb>& orbs) {
    if (orbs.size() < 2) {
        return orbs;
    }
    Orb merged{Element::Raw, 0};
    for (const Orb& orb : orbs) {
        merged.element = react(merged.element, orb.element);
        merged.power = std::min(merged.power + orb.power, maxPower);
    }
    return {merged};
}

template <typename Change> static std::vector<Orb> mapOrbs(std::vector<Orb> orbs, Change change) {
    std::ranges::transform(orbs, orbs.begin(), change);
    return orbs;
}

std::vector<Orb> applyRune(Rune rune, std::vector<Orb> orbs) {
    switch (rune) {
    case Rune::Fire:
    case Rune::Water:
    case Rune::Earth:
    case Rune::Air:
        return mapOrbs(std::move(orbs), [rune](Orb orb) {
            return Orb{react(orb.element, runeElement(rune)), orb.power};
        });
    case Rune::Split:
        return splitAll(orbs);
    case Rune::Merge:
        return mergeAll(orbs);
    case Rune::Amplify:
        return mapOrbs(std::move(orbs),
                       [](Orb orb) { return Orb{orb.element, std::min(orb.power * 2, maxPower)}; });
    case Rune::Filter:
        std::erase_if(orbs, [](const Orb& orb) { return orb.element == Element::Raw; });
        return orbs;
    case Rune::Invert:
        return mapOrbs(std::move(orbs),
                       [](Orb orb) { return Orb{invert(orb.element), orb.power}; });
    default:
        return orbs;
    }
}

std::vector<Orb> applyRecipe(const Recipe& recipe, std::vector<Orb> orbs) {
    for (const Rune rune : recipe) {
        orbs = applyRune(rune, std::move(orbs));
    }
    return orbs;
}

int recipeArity(const Recipe& recipe) {
    return std::ranges::find(recipe, Rune::Merge) == recipe.end() ? 1 : 2;
}

static int runeTicks(Rune rune) {
    switch (rune) {
    case Rune::None:
        return 0;
    case Rune::Amplify:
        return 24;
    case Rune::Delay:
        return 40;
    case Rune::Merge:
        return 8;
    default:
        return 3;
    }
}

int recipeTicks(const Recipe& recipe) {
    int total = 6;
    for (const Rune rune : recipe) {
        total += runeTicks(rune);
    }
    return total;
}

std::vector<Orb> previewRecipe(const Recipe& recipe) {
    return applyRecipe(recipe, std::vector<Orb>(static_cast<std::size_t>(recipeArity(recipe))));
}

} // namespace ley
