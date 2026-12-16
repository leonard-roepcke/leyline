#include <algorithm>
#include <cmath>
#include <optional>

#include "core/random.hpp"
#include "render/palette.hpp"
#include "render/scene.hpp"
#include "render/shapes.hpp"
#include "render/structures.hpp"

namespace ley {

static constexpr Color ember{255, 104, 72, 255};
static constexpr Color baseFill{20, 13, 24, 255};
static constexpr int ammoSlots = 6;

static Element ammoElement(const Structure& tower) {
    return tower.inputs.empty() ? tower.tint : tower.inputs.front().element;
}

static std::optional<Vec> nearestCreature(const World& world, Vec from, float range) {
    std::optional<Vec> best;
    float bestDist = range;
    for (const Creature& creature : world.creatures) {
        const float dist = distance(from, creature.pos);
        if (creature.hp > 0.0F && dist <= bestDist) {
            bestDist = dist;
            best = creature.pos;
        }
    }
    return best;
}

static float aimAngle(const World& world, Tile tile, const Structure& tower, float time) {
    const Vec from = tileCenter(tile);
    const std::optional<Vec> target =
        nearestCreature(world, from, towerStats(ammoElement(tower)).range);
    if (!target) {
        const float seed = unitHash(world.seed, tile.col, tile.row, 11) * tau;
        return seed + std::sin(time * 0.6F + seed) * 0.9F;
    }
    return std::atan2(target->py - from.py, target->px - from.px);
}

static float recoilOf(const Structure& tower) {
    if (tower.timer <= 0) {
        return 0.0F;
    }
    const auto since = static_cast<float>(towerStats(tower.tint).cooldown - tower.timer);
    return std::clamp(1.0F - since / 8.0F, 0.0F, 1.0F);
}

static void drawAmmo(const Structure& tower, Vector2 center) {
    for (int i = 0; i < ammoSlots; ++i) {
        const float angle = static_cast<float>(i) * tau / ammoSlots + tau / 12.0F;
        const Vector2 spot = polar(center, angle, 10.5F);
        const bool loaded = static_cast<std::size_t>(i) < tower.inputs.size();
        const Color color = loaded ? elementColor(tower.inputs[static_cast<std::size_t>(i)].element)
                                   : Color{50, 40, 60, 255};
        drawKite(spot, angle, 2.6F, 2.6F, 3.0F, color);
    }
}

static void drawMuzzle(Vector2 tip, float angle, float recoil, Color tint) {
    if (recoil < 0.25F) {
        return;
    }
    drawGlow(tip, 14.0F * recoil, fade(tint, recoil));
    drawStar(tip, 4, 9.0F * recoil, 2.0F, angle, fade(WHITE, recoil));
}

void drawTower(const World& world, Tile tile, const Structure& tower, float time) {
    const Vector2 center = toPx(tileCenter(tile));
    const Color tint = elementColor(ammoElement(tower));
    const float charge = std::min(1.0F, static_cast<float>(tower.inputs.size()) / 3.0F);
    const float angle = aimAngle(world, tile, tower, time);
    const float recoil = recoilOf(tower);
    const Color frame = mix(ember, tint, 0.3F);
    drawGlow(center, 18.0F + charge * 10.0F, fade(frame, 0.15F + charge * 0.2F));
    drawStar(center, 4, 16.0F, 7.0F, tau / 8.0F, baseFill);
    drawStarLines(center, 4, 16.0F, 7.0F, tau / 8.0F, 1.6F, frame);
    drawAmmo(tower, center);
    const Vector2 pivot = polar(center, angle, -recoil * 4.0F);
    drawKite(pivot, angle, 19.0F, 6.0F, 9.0F, tint);
    drawKite(pivot, angle, 16.0F, 2.0F, 3.5F, mix(tint, WHITE, 0.6F));
    DrawCircleV(pivot, 2.2F, baseFill);
    drawMuzzle(polar(pivot, angle, 19.0F), angle, recoil, tint);
}

void drawTowerRange(const World& world, Tile tile, const Structure& tower, float time) {
    const Vec from = tileCenter(tile);
    const Element element = ammoElement(tower);
    const float range = towerStats(element).range;
    if (!nearestCreature(world, from, range * 1.3F)) {
        return;
    }
    const bool engaged = nearestCreature(world, from, range).has_value();
    drawDashedRing(toPx(from), range * tilePx, 1.6F, 36, time * 0.25F,
                   fade(mix(ember, elementColor(element), 0.5F), engaged ? 0.45F : 0.18F));
}

} // namespace ley
