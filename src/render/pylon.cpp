#include <algorithm>
#include <cmath>

#include "render/machines.hpp"
#include "render/palette.hpp"
#include "render/shapes.hpp"

namespace ley {

static constexpr Color stone{36, 40, 70, 255};
static constexpr Color crystal{190, 225, 255, 255};

void drawPylon(Vector2 center, float time) {
    const float bob = std::sin(time * 2.0F) * 1.5F;
    const float shine = 0.6F + 0.4F * std::sin(time * 3.1F);
    drawGlow(center, pylonRadius * tilePx * 0.35F, fade(crystal, 0.06F));
    DrawEllipse(static_cast<int>(center.x), static_cast<int>(center.y + 9.0F), 7.0F, 2.5F,
                fade(BLACK, 0.5F));
    const Vector2 base{center.x, center.y + 9.0F};
    const Vector2 top{center.x, center.y - 9.0F};
    drawTriangleAny(top, {center.x - 4.0F, base.y}, {center.x, base.y + 1.0F}, stone);
    drawTriangleAny(top, {center.x, base.y + 1.0F}, {center.x + 4.0F, base.y},
                    mix(stone, crystal, 0.25F));
    DrawLineEx(top, {center.x, base.y + 1.0F}, 1.0F, fade(crystal, 0.5F));
    const Vector2 gem{center.x, center.y - 15.0F + bob};
    drawGlow(gem, 16.0F + shine * 4.0F, fade(crystal, 0.45F));
    drawKite(gem, -tau / 4.0F, 5.0F, 5.0F, 6.0F, mix(crystal, WHITE, 0.3F * shine));
    DrawCircleV(gem, 1.4F, WHITE);
}

void drawPylonIcon(Vector2 center, float size, Color color) {
    const Vector2 base{center.x, center.y + size * 0.95F};
    drawTriangleAny({center.x, center.y - size * 0.25F}, {center.x - size * 0.32F, base.y},
                    {center.x + size * 0.32F, base.y}, fade(color, 0.75F));
    drawKite({center.x, center.y - size * 0.7F}, -tau / 4.0F, size * 0.32F, size * 0.32F,
             size * 0.42F, color);
}

} // namespace ley
