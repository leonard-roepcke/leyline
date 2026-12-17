#include "render/economy_hud.hpp"

#include <algorithm>
#include <cmath>
#include <vector>

#include "render/heart.hpp"
#include "render/overlay.hpp"
#include "render/palette.hpp"
#include "render/shapes.hpp"

namespace ley {

static constexpr Color panelFill{11, 11, 22, 220};
static constexpr Color panelLine{42, 42, 72, 255};
static constexpr Color ember{255, 120, 80, 255};
static constexpr Color poorRed{255, 80, 96, 255};
static constexpr float panelWidth = 236.0F;
static constexpr float panelHeight = 58.0F;

static Rectangle essencePanel(Vector2 screen) {
    return {(screen.x - panelWidth) / 2.0F, 18.0F, panelWidth, panelHeight};
}

Vector2 essenceIcon(Vector2 screen) {
    const Rectangle panel = essencePanel(screen);
    return {panel.x + 34.0F, panel.y + panel.height / 2.0F};
}

static Vector2 demandSpot(Vector2 screen) {
    const Rectangle panel = essencePanel(screen);
    return {panel.x + panel.width - 32.0F, panel.y + panel.height / 2.0F};
}

static void drawDigit(int digit, Vector2 topLeft, float height, Color color) {
    const float width = height * 0.5F;
    const float inset = height * 0.05F;
    const float thick = std::max(1.5F, height * 0.13F);
    const float left = topLeft.x;
    const float right = topLeft.x + width;
    const float top = topLeft.y;
    const float mid = topLeft.y + height / 2.0F;
    const float bottom = topLeft.y + height;
    const Vector2 ends[7][2] = {
        {{left + inset, top}, {right - inset, top}},
        {{right, top + inset}, {right, mid - inset}},
        {{right, mid + inset}, {right, bottom - inset}},
        {{left + inset, bottom}, {right - inset, bottom}},
        {{left, mid + inset}, {left, bottom - inset}},
        {{left, top + inset}, {left, mid - inset}},
        {{left + inset, mid}, {right - inset, mid}},
    };
    for (int i = 0; i < 7; ++i) {
        if (segmentLit(digit, i)) {
            DrawLineEx(ends[i][0], ends[i][1], thick, color);
        }
    }
}

void drawDigits(int value, Vector2 topLeft, float height, Color color) {
    const std::vector<int> digits = digitsOf(value);
    const float advance = height * 0.72F;
    for (std::size_t i = 0; i < digits.size(); ++i) {
        drawDigit(digits[i], {topLeft.x + static_cast<float>(i) * advance, topLeft.y}, height,
                  color);
    }
}

static void drawCrystalIcon(Vector2 center, const Counter& counter, float time) {
    const float swell = 1.0F + counter.bump * 0.3F;
    const float shine = 0.5F + 0.5F * std::sin(time * 2.0F);
    drawGlow(center, 26.0F * swell, fade(heartGold, 0.3F + counter.bump * 0.4F + shine * 0.08F));
    drawEssenceCrystal(center, 14.0F * swell, heartGold);
    if (counter.drain <= 0.0F) {
        return;
    }
    for (int i = 0; i < 3; ++i) {
        const float fall = 1.0F - counter.drain + static_cast<float>(i) * 0.12F;
        const Vector2 bit{center.x - 8.0F + static_cast<float>(i) * 8.0F,
                          center.y + 10.0F + fall * 14.0F};
        drawEssenceCrystal(bit, 3.0F, fade(ember, counter.drain));
    }
}

void drawEssencePanel(const World& world, const Counter& counter, Vector2 screen, float time) {
    const Rectangle panel = essencePanel(screen);
    DrawRectangleRounded(panel, 0.5F, 10, panelFill);
    DrawRectangleRoundedLinesEx(panel, 0.5F, 10, 1.5F, mix(panelLine, heartGold, 0.25F));
    const Vector2 icon = essenceIcon(screen);
    drawCrystalIcon(icon, counter, time);
    const float height = 24.0F * (1.0F + counter.bump * 0.12F);
    const Color digits =
        mix(mix(heartGold, WHITE, counter.bump * 0.6F), ember, counter.drain * 0.7F);
    const Vector2 start{icon.x + 28.0F, icon.y - height / 2.0F};
    DrawLineEx({panel.x + panel.width - 62.0F, panel.y + 12.0F},
               {panel.x + panel.width - 62.0F, panel.y + panel.height - 12.0F}, 1.0F, panelLine);
    drawDigits(shownValue(counter), start, height, digits);
    drawDemandBadge(world.demand, demandSpot(screen), 15.0F, time);
}

static Vec asVec(Vector2 point) {
    return {point.x, point.y};
}

void drawEssenceSparks(const Flourishes& fx, const Camera2D& camera, Vector2 screen) {
    const Vector2 target = essenceIcon(screen);
    for (const Flourish& item : fx.items) {
        if (item.kind == FlourishKind::Nova) {
            continue;
        }
        const Vector2 origin = GetWorldToScreen2D(toPx(item.pos), camera);
        const int count = item.kind == FlourishKind::Bounty ? sparkCount + 2 : sparkCount;
        for (int i = 0; i < count; ++i) {
            const float progress = sparkProgress(item.age, i);
            if (progress <= 0.0F || progress >= 1.0F) {
                continue;
            }
            const float bend = (static_cast<float>(i) - static_cast<float>(count) / 2.0F) * 0.09F;
            const Vec spot = sparkPoint(asVec(origin), asVec(target), progress, bend);
            const Vector2 point{spot.px, spot.py};
            DrawCircleV(point, 7.0F + progress * 2.0F, fade(heartGold, 0.18F));
            drawEssenceCrystal(point, 5.0F + progress * 2.0F, mix(heartGold, WHITE, 0.3F));
        }
    }
}

static void drawLevelBadge(int level, Vector2 center) {
    const std::vector<Vector2> outline = heartOutline({center.x, center.y - 3.0F}, 8.0F);
    fillShapeRows(outline, center.y - 6.0F, center.y + 6.0F, fade(heartGold, 0.85F));
    for (int i = 0; i < level; ++i) {
        const float offset = (static_cast<float>(i) - static_cast<float>(level - 1) / 2.0F) * 6.0F;
        DrawCircleV({center.x + offset, center.y + 11.0F}, 2.0F, heartGold);
    }
}

static void drawCost(int cost, Rectangle rect, bool affordable) {
    const float height = 10.0F;
    const auto count = static_cast<int>(digitsOf(cost).size());
    const float width = digitsWidth(count, height);
    const Vector2 corner{rect.x + rect.width - 6.0F - width, rect.y + rect.height - 6.0F - height};
    const Color color = affordable ? heartGold : poorRed;
    drawEssenceCrystal({corner.x - 6.5F, corner.y + height / 2.0F}, 4.6F, color);
    drawDigits(cost, corner, height, color);
}

void drawSlotEconomy(const World& world, Kind kind, Rectangle rect) {
    const Vector2 center{rect.x + rect.width / 2.0F, rect.y + rect.height / 2.0F};
    if (world.researchLevel < unlockLevel(kind)) {
        DrawRectangleRounded(rect, 0.25F, 6, fade(panelFill, 0.6F));
        drawLevelBadge(unlockLevel(kind), center);
        return;
    }
    const bool affordable = canAfford(world, kind);
    if (!affordable) {
        DrawRectangleRounded(rect, 0.25F, 6, fade(panelFill, 0.6F));
        drawLock({rect.x + 12.0F, rect.y + 13.0F}, 6.0F, fade(poorRed, 0.8F));
    }
    drawCost(costOf(kind), rect, affordable);
}

} // namespace ley
