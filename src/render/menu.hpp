#pragma once

#include <cstdint>
#include <optional>
#include <vector>

#include "core/world.hpp"

namespace ley {

enum class MenuItem : std::uint8_t { None, Continue, Easy, Normal, Hard, Quit };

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
MenuButton clockButton(float width, float height);
bool buttonHit(const MenuButton& button, float x, float y);
MenuItem menuHit(const std::vector<MenuButton>& buttons, float x, float y);
std::optional<Difficulty> newGameDifficulty(MenuItem item);
MenuItem difficultyItem(Difficulty difficulty);
MenuItem defaultFocus(bool hasSave);
MenuItem stepFocus(MenuItem focus, int step, bool hasSave);

} // namespace ley
