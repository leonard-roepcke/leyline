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

static void drawLivingMage(const World& world, float time) {
    const Vector2 center = toPx(world.player);
    const float bob = std::sin(time * 4.0F) * 1.5F;
    drawGlow(center, 60.0F, fade(WHITE, 0.12F));
    drawGlow(center, 18.0F, fade({200, 200, 255, 255}, 0.6F));
    DrawTriangle({center.x, center.y - 6 + bob}, {center.x - 7, center.y + 10 + bob},
                 {center.x + 7, center.y + 10 + bob}, {232, 230, 255, 255});
    DrawCircleV({center.x, center.y - 9 + bob}, 5.0F, WHITE);
    drawHealthArc({center.x, center.y + 1.0F}, world.playerHp, time);
}

void drawMage(const World& world, float time) {
    if (playerDead(world)) {
        return;
    }
    drawLivingMage(world, time);
}

} // namespace ley
