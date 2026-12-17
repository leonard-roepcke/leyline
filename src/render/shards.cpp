#include <algorithm>
#include <cmath>

#include "render/fx.hpp"
#include "render/heart.hpp"
#include "render/layout.hpp"
#include "render/machines.hpp"
#include "render/palette.hpp"
#include "render/shapes.hpp"

namespace ley {

static constexpr Color shardEmpty{140, 120, 175, 255};

void drawShard(Vector2 center, float size, float angle, bool filled, float time) {
    if (!filled) {
        const Vector2 tip = polar(center, angle, size);
        const Vector2 tail = polar(center, angle, -size * 0.6F);
        const Vector2 left = polar(center, angle + tau / 4.0F, size * 0.45F);
        const Vector2 right = polar(center, angle - tau / 4.0F, size * 0.45F);
        for (const auto& [from, to] : {std::pair{tip, left}, std::pair{left, tail},
                                       std::pair{tail, right}, std::pair{right, tip}}) {
            DrawLineEx(from, to, 1.3F, fade(shardEmpty, 0.9F));
        }
        return;
    }
    const float shine = 0.5F + 0.5F * std::sin(time * 2.5F + center.x * 0.1F);
    drawGlow(center, size * 2.4F, fade(heartGold, 0.35F + shine * 0.15F));
    drawKite(center, angle, size, size * 0.6F, size * 0.9F,
             mix(heartGold, Color{226, 140, 38, 255}, 0.3F));
    drawKite(center, angle, size * 0.75F, size * 0.1F, size * 0.45F,
             mix(heartGold, WHITE, 0.4F + shine * 0.4F));
}

void drawHeartShards(const World& world, Vector2 center, float time) {
    const int total = maxHeartShards(world.difficulty);
    const int filled = filledShards(world);
    for (int i = 0; i < total; ++i) {
        const float angle = time * 0.35F + static_cast<float>(i) * tau / static_cast<float>(total);
        const Vector2 spot = tiltedPoint({center.x, center.y - 10.0F}, 52.0F, 0.5F, 0.0F, angle);
        if (i < filled) {
            DrawCircleV(spot, 7.0F, Color{40, 16, 6, 200});
        }
        drawShard(spot, 9.0F, -tau / 4.0F, i < filled, time);
    }
}

void drawShardHud(const World& world, Vector2 screen, float time) {
    const Rectangle first = hotbarRect(0, screen);
    const Vector2 gem{first.x - 62.0F, first.y + first.height / 2.0F};
    const int total = maxHeartShards(world.difficulty);
    const int filled = filledShards(world);
    const float spread = 0.4F;
    for (int i = 0; i < total; ++i) {
        const float offset = static_cast<float>(i) - static_cast<float>(total - 1) / 2.0F;
        const float angle = -tau / 4.0F + offset * spread;
        const Vector2 spot = polar(gem, angle, 56.0F);
        const bool lit = i < filled;
        const bool last = lit && filled == 1;
        const float pulse = last ? 0.85F + 0.15F * std::sin(time * 8.0F) : 1.0F;
        if (lit) {
            DrawCircleV(spot, 14.0F, Color{11, 9, 20, 210});
        }
        drawShard(spot, 13.0F * pulse, angle, lit, time);
    }
}

} // namespace ley
