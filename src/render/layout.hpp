#pragma once

#include <optional>

#include <raylib.h>

#include "core/world.hpp"

namespace ley {

inline constexpr int hotbarSlots = 16;

struct HotItem {
    Kind kind;
    int slot;
    Element element = Element::Raw;
};

HotItem hotItem(int index);
std::optional<int> hotIndex(Kind kind, Element element);
Rectangle hotbarRect(int index, Vector2 screen);

} // namespace ley
