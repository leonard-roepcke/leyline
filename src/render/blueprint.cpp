#include <algorithm>
#include <cmath>

#include "render/blueprint.hpp"
#include "render/machines.hpp"
#include "render/palette.hpp"
#include "render/scene.hpp"
#include "render/shapes.hpp"

namespace ley {

static constexpr Color planColor{200, 230, 255, 255};

static void drawDashedSquare(Vector2 center, float half, float time, Color color) {
    const Vector2 corners[] = {{center.x - half, center.y - half},
                               {center.x + half, center.y - half},
                               {center.x + half, center.y + half},
                               {center.x - half, center.y + half}};
    constexpr int dashes = 3;
    const float shift = time * 0.6F - std::floor(time * 0.6F);
    for (int side = 0; side < 4; ++side) {
        const Vector2 from = corners[side];
        const Vector2 to = corners[(side + 1) % 4];
        for (int i = 0; i < dashes; ++i) {
            const float start = (static_cast<float>(i) + shift) / dashes;
            const float end = std::min(1.0F, start + 0.5F / dashes);
            DrawLineEx({from.x + (to.x - from.x) * start, from.y + (to.y - from.y) * start},
                       {from.x + (to.x - from.x) * end, from.y + (to.y - from.y) * end}, 2.0F,
                       color);
        }
    }
}

static void drawPlanTile(const Placement& part, float time, bool next) {
    const Vector2 center = toPx(tileCenter(part.tile));
    const float pulse = 0.5F + 0.5F * std::sin(time * (next ? 5.0F : 2.5F));
    const Color tint = mix(planColor, itemColor(part.kind, part.element), 0.5F);
    const float strength = next ? 0.7F + 0.3F * pulse : 0.45F + 0.2F * pulse;
    DrawRectangleRec({center.x - 14.0F, center.y - 14.0F, 28.0F, 28.0F},
                     fade(tint, 0.16F * strength));
    drawDashedSquare(center, 14.0F, time, fade(tint, strength));
    drawItemIcon(part.kind, part.element, center, 11.0F, fade(tint, strength), part.dir);
    if (!next) {
        return;
    }
    const float bob = std::sin(time * 4.0F) * 3.0F;
    drawGlow(center, 30.0F, fade(tint, 0.3F * pulse));
    DrawRing(center, 18.0F + pulse * 4.0F, 19.5F + pulse * 4.0F, 0, 360, 32,
             fade(WHITE, 0.5F * (1.0F - pulse)));
    drawChevron({center.x, center.y - 22.0F + bob}, tau / 4.0F, 8.0F, 3.0F, WHITE);
}

static void drawFlowArrow(Vector2 from, Vector2 to, float time, float alpha) {
    const float angle = std::atan2(to.y - from.y, to.x - from.x);
    for (int i = 0; i < 3; ++i) {
        const float shifted = time * 0.9F + static_cast<float>(i) / 3.0F;
        const float phase = shifted - std::floor(shifted);
        const Vector2 dot{from.x + (to.x - from.x) * phase, from.y + (to.y - from.y) * phase};
        DrawCircleV(dot, 1.8F, fade(planColor, alpha * std::sin(phase * tau / 2.0F)));
    }
    const Vector2 middle{(from.x + to.x) / 2.0F, (from.y + to.y) / 2.0F};
    drawChevron(polar(middle, angle, 3.0F), angle, 4.0F, 1.6F, fade(planColor, alpha * 0.8F));
}

void drawBlueprint(const World& world, float time) {
    if (blueprintDone(world)) {
        return;
    }
    const std::vector<Placement> plan = starterBlueprint(world);
    bool pointed = false;
    for (std::size_t i = 0; i < plan.size(); ++i) {
        if (placementBuilt(world, plan[i])) {
            continue;
        }
        drawPlanTile(plan[i], time, !pointed);
        pointed = true;
    }
    for (std::size_t i = 0; i + 1 < plan.size(); ++i) {
        const bool built = placementBuilt(world, plan[i]) && placementBuilt(world, plan[i + 1]);
        drawFlowArrow(toPx(tileCenter(plan[i].tile)), toPx(tileCenter(plan[i + 1].tile)), time,
                      built ? 0.25F : 0.8F);
    }
}

} // namespace ley
