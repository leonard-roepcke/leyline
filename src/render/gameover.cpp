#include "render/gameover.hpp"

#include <algorithm>
#include <cmath>

#include "core/random.hpp"
#include "render/fx.hpp"
#include "render/heart.hpp"
#include "render/menu.hpp"
#include "render/palette.hpp"
#include "render/shapes.hpp"

namespace ley {

static constexpr Color eyeRed{255, 40, 70, 255};
static constexpr Color moonPale{201, 196, 255, 255};
static constexpr Color backdrop{11, 9, 20, 235};

Grade gameOverGrade(float age) {
    const float progress = gameOverProgress(age);
    return {0.85F * progress, fade(Color{120, 0, 24, 255}, 0.5F + 0.4F * progress)};
}

static Vector2 edgeSpot(Vector2 screen, int index, float depth) {
    const float along = unitHash(41, index, 0, 1);
    const float inset = 18.0F + unitHash(41, index, 0, 2) * depth;
    switch (index % 4) {
    case 0:
        return {along * screen.x, inset};
    case 1:
        return {screen.x - inset, along * screen.y};
    case 2:
        return {along * screen.x, screen.y - inset};
    default:
        return {inset, along * screen.y};
    }
}

static void drawEyePair(Vector2 center, float size, float open, Color color) {
    for (const float side : {-1.0F, 1.0F}) {
        const Vector2 eye{center.x + side * size * 1.1F, center.y};
        drawGlow(eye, size * 3.0F, fade(color, 0.25F));
        drawKite(eye, side < 0.0F ? 0.25F : tau / 2.0F - 0.25F, size, size * 0.6F,
                 size * 0.9F * open, color);
    }
}

static void drawEdgeEyes(Vector2 screen, float progress, float time) {
    const int count = static_cast<int>(progress * 70.0F);
    for (int i = 0; i < count; ++i) {
        const Vector2 spot = edgeSpot(screen, i, 40.0F + progress * 150.0F);
        const float blink = std::sin(time * (0.7F + unitHash(41, i, 1, 3)) + static_cast<float>(i));
        const float open = blink > 0.94F ? 0.15F : 1.0F;
        const float size = 4.0F + unitHash(41, i, 2, 4) * 5.0F;
        const float appear = std::clamp(progress * 70.0F - static_cast<float>(i), 0.0F, 1.0F);
        drawEyePair(spot, size, open, fade(eyeRed, appear * (0.6F + 0.4F * unitHash(41, i, 3, 5))));
    }
}

static void drawFallingShard(Vector2 screen, float age) {
    const Vector2 rest{screen.x / 2.0F, screen.y / 2.0F - 40.0F};
    if (age < 1.1F) {
        const float fall = age / 1.1F;
        const Vector2 spot{rest.x, screen.y * 0.18F + (rest.y - screen.y * 0.18F) * fall * fall};
        drawShard(spot, 26.0F, -tau / 4.0F + fall * 0.6F, true, age);
        return;
    }
    const float scatter = std::min(1.0F, (age - 1.1F) / 0.6F);
    drawGlow(rest, 60.0F, fade(eyeRed, 0.4F * (1.0F - scatter)));
    for (int i = 0; i < 7; ++i) {
        const float angle = -tau / 2.0F + static_cast<float>(i) * tau / 12.0F;
        const Vector2 spot = polar(rest, angle, 8.0F + scatter * 34.0F);
        drawKite({spot.x, spot.y + scatter * 14.0F}, angle + scatter * 3.0F, 8.0F, 4.0F, 6.0F,
                 fade(mix(heartGold, Color{90, 60, 40, 255}, scatter), 0.9F));
    }
}

static void drawMoon(Vector2 center, float radius, Color color) {
    DrawCircleV(center, radius, color);
    DrawCircleV({center.x + radius * 0.45F, center.y - radius * 0.3F}, radius * 0.85F, backdrop);
}

static void drawWavePips(int wave, Vector2 screen, float age) {
    const int shown = std::min(std::max(wave, 0), 30);
    const int perRow = 10;
    for (int i = 0; i < shown; ++i) {
        const float appear =
            std::clamp((age - 1.6F) * 8.0F - static_cast<float>(i) * 0.5F, 0.0F, 1.0F);
        const int row = i / perRow;
        const int inRow = std::min(perRow, shown - row * perRow);
        const float offset = static_cast<float>(i % perRow) - static_cast<float>(inRow - 1) / 2.0F;
        const Vector2 spot{screen.x / 2.0F + offset * 34.0F,
                           screen.y / 2.0F + 70.0F + static_cast<float>(row) * 34.0F};
        DrawCircleV(spot, 15.0F * appear, fade(backdrop, appear));
        drawMoon(spot, 10.0F * appear, fade(moonPale, appear));
    }
}

static void drawHomeIcon(Vector2 center, float size, float time, Color color) {
    const float thick = std::max(2.0F, size * 0.1F);
    const Vector2 roof{center.x, center.y - size * 0.95F};
    const Vector2 left{center.x - size * 0.8F, center.y - size * 0.15F};
    const Vector2 right{center.x + size * 0.8F, center.y - size * 0.15F};
    DrawLineEx(left, roof, thick, color);
    DrawLineEx(roof, right, thick, color);
    DrawLineEx({left.x + size * 0.15F, left.y}, {left.x + size * 0.15F, center.y + size * 0.8F},
               thick, color);
    DrawLineEx({right.x - size * 0.15F, right.y}, {right.x - size * 0.15F, center.y + size * 0.8F},
               thick, color);
    DrawLineEx({left.x + size * 0.1F, center.y + size * 0.8F},
               {right.x - size * 0.1F, center.y + size * 0.8F}, thick, color);
    for (int i = 0; i < 3; ++i) {
        drawSpiralArm({center.x, center.y + size * 0.3F}, size * 0.05F, size * 0.38F,
                      time * 2.0F + static_cast<float>(i) * tau / 3.0F, 2.2F, thick * 0.8F,
                      fade(color, 0.8F));
    }
}

static void drawRetryIcon(Vector2 center, float size, Color color) {
    const float thick = std::max(2.0F, size * 0.14F);
    DrawRing(center, size * 0.7F - thick, size * 0.7F, 50.0F, 330.0F, 36, color);
    const Vector2 tip = polar(center, 50.0F / 360.0F * tau, size * 0.7F - thick / 2.0F);
    const float angle = 50.0F / 360.0F * tau - tau / 4.0F;
    drawTriangleAny(polar(tip, angle, size * 0.38F), polar(tip, angle + tau / 4.0F, size * 0.3F),
                    polar(tip, angle - tau / 4.0F, size * 0.3F), color);
}

static void drawChoice(const MenuButton& button, float alpha, bool hovered, float time) {
    const Vector2 center{button.x, button.y};
    const Color tint = button.item == MenuItem::Home ? Color{190, 110, 255, 255} : heartGold;
    const float radius = button.radius * (hovered ? 1.1F : 1.0F);
    drawGlow(center, radius * 2.0F, fade(tint, alpha * (hovered ? 0.4F : 0.18F)));
    DrawCircleV(center, radius, fade(backdrop, alpha));
    DrawRing(center, radius - 2.0F, radius, 0, 360, 48,
             fade(tint, alpha * (hovered ? 1.0F : 0.6F)));
    const Color icon = fade(hovered ? mix(tint, WHITE, 0.4F) : tint, alpha);
    if (button.item == MenuItem::Home) {
        drawHomeIcon(center, radius * 0.55F, time, icon);
        return;
    }
    drawRetryIcon(center, radius * 0.75F, icon);
}

void drawGameOver(const World& world, Vector2 screen, float age, float time, Vector2 mouse) {
    const float progress = gameOverProgress(age);
    DrawRectangle(0, 0, static_cast<int>(screen.x), static_cast<int>(screen.y),
                  fade(BLACK, 0.5F * progress));
    drawEdgeEyes(screen, progress, time);
    drawFallingShard(screen, age);
    drawWavePips(world.wave, screen, age);
    const float alpha = std::clamp((age - 1.6F) / 0.6F, 0.0F, 1.0F);
    if (alpha <= 0.0F) {
        return;
    }
    for (const MenuButton& button : gameOverButtons(screen.x, screen.y)) {
        drawChoice(button, alpha, buttonHit(button, mouse.x, mouse.y), time);
    }
}

} // namespace ley
