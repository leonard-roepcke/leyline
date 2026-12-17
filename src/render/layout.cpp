#include "render/layout.hpp"

namespace ley {

static constexpr float slotSize = 60.0F;
static constexpr float slotGap = 10.0F;

HotItem hotItem(int index) {
    const std::vector<BuildOption> options = buildOptions(World{});
    const BuildOption& option = options.at(static_cast<std::size_t>(index));
    return {option.kind, 0, option.element};
}

int hotKey(int index) {
    if (index < 9) {
        return KEY_ONE + index;
    }
    return index == 9 ? KEY_ZERO : KEY_NULL;
}

std::optional<int> hotIndex(Kind kind, int slot) {
    for (int i = 0; i < hotbarSlots; ++i) {
        const HotItem item = hotItem(i);
        if (item.kind == kind && (kind != Kind::Glyph || item.slot == slot)) {
            return i;
        }
    }
    return std::nullopt;
}

Rectangle hotbarRect(int index, Vector2 screen) {
    const float width = hotbarSlots * slotSize + (hotbarSlots - 1) * slotGap;
    const float left = (screen.x - width) / 2.0F;
    return {left + static_cast<float>(index) * (slotSize + slotGap), screen.y - 84.0F, slotSize,
            slotSize};
}

Rectangle forgePanel(Vector2 screen) {
    return {(screen.x - 640.0F) / 2.0F, (screen.y - 380.0F) / 2.0F - 40.0F, 640.0F, 380.0F};
}

Rectangle forgeTab(int slot, Vector2 screen) {
    const Rectangle panel = forgePanel(screen);
    return {panel.x + 24.0F + static_cast<float>(slot) * 74.0F, panel.y + 20.0F, 64.0F, 52.0F};
}

Rectangle forgeCell(int cell, Vector2 screen) {
    const Rectangle panel = forgePanel(screen);
    return {panel.x + 24.0F + static_cast<float>(cell % 3) * 72.0F,
            panel.y + 92.0F + static_cast<float>(cell / 3) * 72.0F, 64.0F, 64.0F};
}

Rectangle forgePalette(int index, Vector2 screen) {
    const Rectangle panel = forgePanel(screen);
    return {panel.x + 280.0F + static_cast<float>(index % 5) * 68.0F,
            panel.y + 92.0F + static_cast<float>(index / 5) * 68.0F, 60.0F, 60.0F};
}

Rectangle forgePreview(Vector2 screen) {
    const Rectangle panel = forgePanel(screen);
    return {panel.x + 280.0F, panel.y + 240.0F, 332.0F, 116.0F};
}

Rune paletteRune(int index) {
    return static_cast<Rune>(index + 1);
}

} // namespace ley
