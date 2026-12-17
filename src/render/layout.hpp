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
int hotKey(int index);
std::optional<int> hotIndex(Kind kind, int slot);
Rectangle hotbarRect(int index, Vector2 screen);
Rectangle forgePanel(Vector2 screen);
Rectangle forgeTab(int slot, Vector2 screen);
Rectangle forgeCell(int cell, Vector2 screen);
Rectangle forgePalette(int index, Vector2 screen);
Rectangle forgePreview(Vector2 screen);
Rune paletteRune(int index);
inline constexpr int paletteSize = runeCount - 1;

} // namespace ley
