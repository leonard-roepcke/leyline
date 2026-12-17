#include <algorithm>
#include <cmath>

#include "render/actors.hpp"
#include "render/palette.hpp"
#include "render/shapes.hpp"

namespace ley {

static constexpr Color hurtRed{255, 59, 92, 255};
static constexpr Color healthy{150, 255, 214, 255};

static void drawHealthArc(Vector2 center, float hp, float time) {
    const float ratio = std::clamp(hp / playerMaxHp, 0.0F, 1.0F);
    if (ratio >= 0.999F) {
        return;
    }
    const float beat = ratio < 0.35F ? 0.6F + 0.4F * std::sin(time * 9.0F) : 1.0F;
    const Color color = mix(hurtRed, healthy, std::clamp((ratio - 0.2F) / 0.6F, 0.0F, 1.0F));
    DrawRing(center, 19.0F, 21.0F, 0, 360, 48, fade(WHITE, 0.08F));
    DrawRing(center, 18.5F, 21.5F, 90.0F - 180.0F * ratio, 90.0F + 180.0F * ratio, 48,
             fade(color, 0.85F * beat));
}

static constexpr Color staffCyan{79, 227, 255, 255};
static constexpr Color robe{232, 230, 255, 255};

static Vector2 offset(Vector2 origin, float scale, float dx, float dy) {
    return {origin.x + dx * scale, origin.y + dy * scale};
}

static void drawRobe(Vector2 feet, float scale, float bob, float flutter) {
    const Vector2 neck = offset(feet, scale, 0.0F, -34.0F + bob);
    const Vector2 hem = offset(feet, scale, -14.0F - flutter, 0.0F);
    drawTriangleAny(neck, hem, offset(feet, scale, 11.0F, 0.0F), robe);
    drawTriangleAny(neck, hem, offset(feet, scale, -22.0F - flutter, -6.0F), {170, 160, 230, 255});
    const Vector2 head = offset(neck, scale, 0.0F, -6.0F);
    DrawCircleV(head, 7.5F * scale, WHITE);
    drawTriangleAny(offset(neck, scale, -7.0F, -8.0F), offset(neck, scale, 7.0F, -8.0F),
                    offset(neck, scale, -2.0F, -22.0F), robe);
}

static void drawStaff(Vector2 feet, float scale, float bob, float time) {
    const Vector2 top = offset(feet, scale, 17.0F, -52.0F + bob);
    DrawLineEx(offset(feet, scale, 13.0F, 2.0F), top, std::max(1.5F, 2.5F * scale),
               {200, 190, 240, 255});
    drawGlow(top, 34.0F * scale, fade(staffCyan, 0.55F + 0.2F * std::sin(time * 3.0F)));
    DrawCircleV(top, 4.5F * scale, mix(staffCyan, WHITE, 0.6F));
    drawStar(top, 4, 11.0F * scale, 2.0F * scale, time * 0.8F, fade(WHITE, 0.8F));
}

void drawMageFigure(Vector2 feet, float scale, float time) {
    const float bob = std::sin(time * 1.6F) * 2.0F;
    const float flutter = std::sin(time * 2.3F) * 3.0F;
    DrawEllipse(static_cast<int>(feet.x), static_cast<int>(feet.y), 16.0F * scale, 5.0F * scale,
                fade(BLACK, 0.5F));
    drawGlow(offset(feet, scale, 0.0F, -26.0F), 90.0F * scale, fade(WHITE, 0.1F));
    drawRobe(feet, scale, bob, flutter);
    drawStaff(feet, scale, bob, time);
}

static void drawLivingMage(const World& world, float time) {
    const Vector2 center = toPx(world.player);
    drawGlow(center, 40.0F, fade(BLACK, 0.35F));
    drawMageFigure({center.x - 2.0F, center.y + 11.0F}, 0.55F, time);
    drawHealthArc({center.x, center.y + 1.0F}, world.playerHp, time);
}

void drawMage(const World& world, float time) {
    if (playerDead(world)) {
        return;
    }
    drawLivingMage(world, time);
}

} // namespace ley
