#pragma once

#include <cstdint>
#include <optional>
#include <vector>

#include "core/world.hpp"

namespace ley {

enum class MenuItem : std::uint8_t { None, Continue, Easy, Normal, Hard, Quit, Home, Retry };

struct MenuButton {
    MenuItem item = MenuItem::None;
    float x = 0;
    float y = 0;
    float radius = 0;
};

inline constexpr float titleWidth = 1600.0F;
inline constexpr float titleHeight = 900.0F;

float titleScale(float width, float height);
std::vector<MenuButton> menuButtons(float width, float height, bool hasSave);
MenuButton respawnButton(float width, float height);
std::vector<MenuButton> gameOverButtons(float width, float height);
MenuButton clockButton(float width, float height);
bool buttonHit(const MenuButton& button, float px, float py);
MenuItem menuHit(const std::vector<MenuButton>& buttons, float px, float py);
std::optional<Difficulty> newGameDifficulty(MenuItem item);
MenuItem difficultyItem(Difficulty difficulty);
MenuItem defaultFocus(bool hasSave);
MenuItem stepFocus(MenuItem focus, int step, bool hasSave);

inline constexpr int digitKeys = 10;
inline constexpr int shiftedSlots = 6;

struct KeyCap {
    int digit = 0;
    bool shift = false;
    bool bound = false;
    bool operator==(const KeyCap&) const = default;
};

KeyCap slotKey(int index);
std::optional<int> slotForKey(int digit, bool shift);

} // namespace ley
