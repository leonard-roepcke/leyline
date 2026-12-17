#include "render/layout.hpp"

namespace ley {

static constexpr float slotSize = 60.0F;
static constexpr float slotGap = 10.0F;

HotItem hotItem(int index) {
    const std::vector<BuildOption> options = buildOptions(World{});
    const BuildOption& option = options.at(static_cast<std::size_t>(index));
    return {option.kind, 0, option.element};
}

std::optional<int> hotIndex(Kind kind, Element element) {
    for (int i = 0; i < hotbarSlots; ++i) {
        const HotItem item = hotItem(i);
        if (item.kind == kind && (kind != Kind::Infuser || item.element == element)) {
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

} // namespace ley
