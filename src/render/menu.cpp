#include "render/menu.hpp"

#include <algorithm>
#include <iterator>

namespace ley {

float titleScale(float width, float height) {
    return std::min(width / titleWidth, height / titleHeight);
}

std::vector<MenuButton> menuButtons(float width, float height, bool hasSave) {
    const float scale = titleScale(width, height);
    const float middleX = width / 2.0F;
    const float rowY = height / 2.0F + 340.0F * scale;
    std::vector<MenuButton> buttons;
    if (hasSave) {
        buttons.push_back(
            {MenuItem::Continue, middleX, height / 2.0F + 228.0F * scale, 50.0F * scale});
    }
    const MenuItem levels[] = {MenuItem::Easy, MenuItem::Normal, MenuItem::Hard};
    for (int i = 0; i < 3; ++i) {
        const float offset = static_cast<float>(i - 1) * 136.0F * scale;
        buttons.push_back({levels[i], middleX + offset, rowY, 40.0F * scale});
    }
    buttons.push_back(
        {MenuItem::Quit, width - 52.0F * scale, height - 52.0F * scale, 24.0F * scale});
    return buttons;
}

MenuButton respawnButton(float width, float height) {
    const float scale = std::max(0.6F, titleScale(width, height));
    return {MenuItem::Continue, width / 2.0F, height / 2.0F + 170.0F * scale, 64.0F * scale};
}

std::vector<MenuButton> gameOverButtons(float width, float height) {
    const float scale = std::max(0.6F, titleScale(width, height));
    const float rowY = height / 2.0F + 230.0F * scale;
    return {{MenuItem::Home, width / 2.0F - 120.0F * scale, rowY, 48.0F * scale},
            {MenuItem::Retry, width / 2.0F + 120.0F * scale, rowY, 48.0F * scale}};
}

MenuButton clockButton(float width, float height) {
    static_cast<void>(height);
    return {MenuItem::None, width - 150.0F, 64.0F, 26.0F};
}

bool buttonHit(const MenuButton& button, float px, float py) {
    const float dx = px - button.x;
    const float dy = py - button.y;
    return dx * dx + dy * dy <= button.radius * button.radius;
}

MenuItem menuHit(const std::vector<MenuButton>& buttons, float px, float py) {
    const auto found = std::ranges::find_if(
        buttons, [px, py](const MenuButton& button) { return buttonHit(button, px, py); });
    return found == buttons.end() ? MenuItem::None : found->item;
}

std::optional<Difficulty> newGameDifficulty(MenuItem item) {
    switch (item) {
    case MenuItem::Easy:
        return Difficulty::Easy;
    case MenuItem::Normal:
        return Difficulty::Normal;
    case MenuItem::Hard:
        return Difficulty::Hard;
    default:
        return std::nullopt;
    }
}

MenuItem difficultyItem(Difficulty difficulty) {
    switch (difficulty) {
    case Difficulty::Easy:
        return MenuItem::Easy;
    case Difficulty::Hard:
        return MenuItem::Hard;
    default:
        return MenuItem::Normal;
    }
}

MenuItem defaultFocus(bool hasSave) {
    return hasSave ? MenuItem::Continue : MenuItem::Normal;
}

KeyCap slotKey(int index) {
    if (index < 0 || index >= digitKeys + shiftedSlots) {
        return {};
    }
    const int place = index % digitKeys;
    return {(place + 1) % digitKeys, index >= digitKeys, true};
}

std::optional<int> slotForKey(int digit, bool shift) {
    if (digit < 0 || digit >= digitKeys) {
        return std::nullopt;
    }
    const int place = (digit + digitKeys - 1) % digitKeys;
    if (!shift) {
        return place;
    }
    return place < shiftedSlots ? std::optional<int>{digitKeys + place} : std::nullopt;
}

MenuItem stepFocus(MenuItem focus, int step, bool hasSave) {
    std::vector<MenuItem> order{MenuItem::Easy, MenuItem::Normal, MenuItem::Hard};
    if (hasSave) {
        order.insert(order.begin(), MenuItem::Continue);
    }
    const auto found = std::ranges::find(order, focus);
    if (found == order.end()) {
        return defaultFocus(hasSave);
    }
    const auto index = std::distance(order.begin(), found) + step;
    const auto last = static_cast<std::ptrdiff_t>(order.size()) - 1;
    return order[static_cast<std::size_t>(std::clamp<std::ptrdiff_t>(index, 0, last))];
}

} // namespace ley
