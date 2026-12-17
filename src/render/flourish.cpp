#include <algorithm>
#include <cmath>
#include <vector>

#include "core/random.hpp"
#include "render/heart.hpp"
#include "render/palette.hpp"
#include "render/shapes.hpp"

namespace ley {

static constexpr Color lifeGold{200, 255, 140, 255};

static float easeOut(float amount) {
    const float rest = 1.0F - std::clamp(amount, 0.0F, 1.0F);
    return 1.0F - rest * rest * rest;
}

static void drawRisingRings(Vector2 center, float age, Color tint) {
    for (int i = 0; i < 4; ++i) {
        const float local = (age - static_cast<float>(i) * 0.18F) / 1.4F;
        if (local <= 0.0F || local >= 1.0F) {
            continue;
        }
        const float radius = 20.0F + easeOut(local) * 26.0F;
        const Vector2 spot{center.x, center.y - easeOut(local) * 90.0F};
        DrawEllipseLines(static_cast<int>(spot.x), static_cast<int>(spot.y), radius, radius * 0.32F,
                         fade(mix(tint, WHITE, 0.3F), 1.0F - local));
        DrawEllipseLines(static_cast<int>(spot.x), static_cast<int>(spot.y) + 1, radius,
                         radius * 0.32F, fade(tint, 0.7F * (1.0F - local)));
    }
}

static void drawHeartNova(const Flourish& item) {
    const Vector2 center = toPx(item.pos);
    const float phase = item.age / flourishDuration(item.kind);
    const Color tint = mix(heartGold, elementColor(item.element), 0.25F);
    const float radius = easeOut(phase) * 8.0F * tilePx;
    const float alpha = 1.0F - phase;
    drawGlow(center, 60.0F + radius * 0.4F, fade(heartGold, 0.4F * alpha * alpha));
    DrawRing(center, std::max(0.0F, radius - 12.0F * alpha), radius, 0, 360, 96,
             fade(mix(heartGold, WHITE, 0.4F), alpha));
    DrawRing(center, radius * 0.6F, radius * 0.6F + 2.5F, 0, 360, 96, fade(tint, 0.6F * alpha));
    for (int i = 0; i < 12; ++i) {
        const float angle = static_cast<float>(i) * tau / 12.0F;
        drawSpike(polar(center, angle, 14.0F + radius * 0.25F), angle, 26.0F * alpha, 5.0F,
                  fade(heartGold, alpha));
    }
    drawRisingRings(center, item.age, tint);
}

static void drawDigestFlash(const Flourish& item) {
    const Vector2 center = toPx(item.pos);
    const float phase = item.age / 0.6F;
    if (phase >= 1.0F) {
        return;
    }
    const Color color = elementColor(item.element);
    for (int i = 0; i < 6; ++i) {
        const float angle = static_cast<float>(i) * tau / 6.0F + item.age * 2.0F;
        const Vector2 spark = polar(center, angle, 8.0F + easeOut(phase) * 26.0F);
        DrawCircleV(spark, 2.0F * (1.0F - phase), fade(mix(color, heartGold, phase), 1.0F - phase));
    }
}

static void drawBountyBurst(const Flourish& item) {
    const Vector2 center = toPx(item.pos);
    const float phase = item.age / 0.5F;
    if (phase >= 1.0F) {
        return;
    }
    drawGlow(center, 26.0F, fade(heartGold, 0.5F * (1.0F - phase)));
    for (int i = 0; i < 8; ++i) {
        const float angle = static_cast<float>(i) * tau / 8.0F;
        drawEssenceCrystal(polar(center, angle, easeOut(phase) * 20.0F), 3.5F * (1.0F - phase),
                           heartGold);
    }
}

void drawFlourishes(const Flourishes& fx) {
    for (const Flourish& item : fx.items) {
        switch (item.kind) {
        case FlourishKind::Nova:
            drawHeartNova(item);
            break;
        case FlourishKind::Digest:
            drawDigestFlash(item);
            break;
        case FlourishKind::Bounty:
            drawBountyBurst(item);
            break;
        case FlourishKind::Unlock:
            drawUnlock(item);
            break;
        case FlourishKind::Shatter:
            drawShatter(item);
            break;
        }
    }
}

static void drawRegenMotes(Vector2 center, float seed, float time) {
    for (int i = 0; i < 3; ++i) {
        const float shifted = time * 0.55F + seed + static_cast<float>(i) / 3.0F;
        const float phase = shifted - std::floor(shifted);
        const Vector2 mote{
            center.x + std::sin(phase * 7.0F + seed * 9.0F + static_cast<float>(i) * 2.0F) * 8.0F,
            center.y + 8.0F - phase * 26.0F};
        const float alpha = std::sin(phase * tau / 2.0F);
        DrawCircleV(mote, 2.1F, fade(mix(lifeGold, heartGold, phase), 0.9F * alpha));
    }
}

static void drawLeylineCharge(const World& world, Tile tile, const Structure& tower) {
    const std::optional<LeylineTier> tier = leylineTier(world, tile);
    if (!tier || tower.energy <= 0.0F) {
        return;
    }
    const float charge =
        std::clamp(tower.energy / static_cast<float>(leylineAmmoPeriod), 0.0F, 1.0F);
    const Vector2 center = toPx(tileCenter(tile));
    const Color color = tierColor(*tier);
    DrawRing(center, 18.0F, 21.0F, 90.0F - 70.0F, 90.0F + 70.0F, 20, fade(color, 0.22F));
    DrawRing(center, 18.0F, 21.0F, 90.0F + 70.0F - 140.0F * charge, 90.0F + 70.0F, 20,
             fade(mix(color, WHITE, 0.2F), 0.95F));
}

static bool visible(const TileRange& range, Tile tile) {
    return tile.col >= range.minCol && tile.col <= range.maxCol && tile.row >= range.minRow &&
           tile.row <= range.maxRow;
}

void drawVitality(const World& world, const TileRange& range, float time) {
    const std::vector<LightSource> sources = sanctuarySources(world);
    for (const auto& [tile, structure] : world.structures) {
        if (!visible(range, tile)) {
            continue;
        }
        if (structure.kind == Kind::Tower) {
            drawLeylineCharge(world, tile, structure);
        }
        const bool hurt = structure.hp < structureMaxHp(structure.kind) - 0.01F;
        if (hurt && lightFrom(sources, tileCenter(tile)) >= sanctuaryLight) {
            drawRegenMotes(toPx(tileCenter(tile)), unitHash(17, tile.col, tile.row, 1), time);
        }
    }
}

} // namespace ley
