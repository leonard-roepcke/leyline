#include <algorithm>
#include <cmath>

#include "render/actors.hpp"
#include "render/palette.hpp"
#include "render/shapes.hpp"
#include "render/structures.hpp"
#include "render/title.hpp"
#include "render/title_parts.hpp"

namespace ley {

static constexpr Color discFill{11, 9, 22, 240};
static constexpr Color quitRed{255, 59, 92, 255};

static void drawLeyBar(Vector2 center, float radius, float time) {
    constexpr int segments = 16;
    for (const float side : {-1.0F, 1.0F}) {
        for (int i = 0; i < segments; ++i) {
            const float near = radius * 1.25F + static_cast<float>(i) * 22.0F;
            const float alpha = 1.0F - static_cast<float>(i) / segments;
            const float pulse = 0.6F + 0.4F * std::sin(time * 2.0F - static_cast<float>(i) * 0.5F);
            const Vector2 from{center.x + side * near, center.y};
            const Vector2 to{center.x + side * (near + 22.0F), center.y};
            DrawLineEx(from, to, 2.0F, fade(titleCyan, alpha * 0.8F * pulse));
            if (i % 4 == 1) {
                drawDot(from, 3.0F * alpha + 1.0F, fade(mix(titleCyan, WHITE, 0.5F), alpha));
            }
        }
        drawKite({center.x + side * radius * 1.12F, center.y}, side > 0 ? 0.0F : tau / 2.0F, 9.0F,
                 4.0F, 8.0F, fade(titleCyan, 0.9F));
    }
}

void drawSigil(Vector2 center, float radius, float time) {
    drawGlow(center, radius * 3.2F, fade(titleViolet, 0.22F));
    drawLeyBar(center, radius, time);
    DrawCircleV(center, radius, {10, 8, 24, 230});
    drawDashedRing(center, radius * 1.08F, 2.0F, 24, time * 0.15F, fade(titleViolet, 0.9F));
    DrawRing(center, radius * 0.95F, radius, 0, 360, 72, fade(titleViolet, 0.6F));
    drawStarLines(center, 6, radius * 0.66F, radius * 0.36F, -time * 0.25F, 1.8F,
                  fade(kindColor(Kind::Glyph), 0.85F));
    constexpr Rune runes[] = {Rune::Fire, Rune::Water, Rune::Earth, Rune::Air};
    for (int i = 0; i < 4; ++i) {
        const float angle = static_cast<float>(i) * tau / 4.0F - tau / 4.0F + time * 0.08F;
        const Vector2 spot = polar(center, angle, radius * 0.8F);
        DrawCircleV(spot, radius * 0.17F, {14, 12, 30, 255});
        drawRune(runes[i], spot, radius * 0.11F, runeColor(runes[i]));
    }
    const float breath = 1.0F + 0.08F * std::sin(time * 1.5F);
    drawGlow(center, radius * 0.6F, fade(titleCyan, 0.6F));
    drawKite(center, 0.0F, radius * 0.34F * breath, radius * 0.34F * breath, radius * 0.3F,
             mix(titleCyan, WHITE, 0.3F));
    DrawCircleV(center, radius * 0.09F, {10, 8, 24, 255});
}

static Color difficultyColor(Difficulty difficulty) {
    switch (difficulty) {
    case Difficulty::Easy:
        return {150, 255, 214, 255};
    case Difficulty::Hard:
        return quitRed;
    default:
        return titleGold;
    }
}

void drawDifficultyIcon(Difficulty difficulty, Vector2 center, float radius, float time) {
    const int count = static_cast<int>(difficulty) + 1;
    const float size = radius * (count == 1 ? 0.46F : count == 2 ? 0.33F : 0.29F);
    const Vector2 spots[3][3] = {
        {{0.0F, 0.0F}},
        {{-0.34F, 0.04F}, {0.34F, 0.04F}},
        {{-0.38F, 0.2F}, {0.38F, 0.2F}, {0.0F, -0.24F}},
    };
    for (int i = 0; i < count; ++i) {
        const Vector2 offset = spots[count - 1][i];
        const Vector2 spot{center.x + offset.x * radius, center.y + offset.y * radius};
        drawShadow(CreatureKind::Shade, spot, size, static_cast<float>(i) * 2.1F, time);
    }
}

static void drawButtonBase(const MenuButton& button, float radius, Color color, bool lit,
                           float time) {
    const Vector2 center{button.x, button.y};
    if (lit) {
        drawGlow(center, radius * 2.0F, fade(color, 0.3F));
        drawDashedRing(center, radius * 1.2F, 2.0F, 12, time * 0.6F, fade(color, 0.8F));
    }
    DrawCircleV(center, radius, discFill);
    DrawRing(center, radius - (lit ? 3.5F : 2.0F), radius, 0, 360, 64, fade(color, lit ? 1 : 0.8F));
}

static void drawPlay(Vector2 center, float radius, float bright) {
    const Vector2 tip{center.x + radius * 0.42F, center.y};
    const Vector2 top{center.x - radius * 0.26F, center.y - radius * 0.4F};
    const Vector2 bottom{center.x - radius * 0.26F, center.y + radius * 0.4F};
    drawGlow(center, radius * 0.9F, fade(titleGold, 0.35F * bright));
    drawTriangleAny(tip, top, bottom, fade(mix(titleGold, WHITE, 0.6F), 0.6F + 0.4F * bright));
}

static void drawContinue(const MenuButton& button, float radius, bool lit,
                         std::optional<Difficulty> saved, float time) {
    const Color violet{190, 110, 255, 255};
    const Vector2 center{button.x, button.y};
    drawButtonBase(button, radius, violet, lit, time);
    Structure gate;
    gate.energy = portalCharge * 0.25F;
    drawScaledAt(center, radius / 17.0F, [&gate, time] { drawPortal(gate, {0, 0}, time); });
    drawPlay(center, radius, lit ? 1.0F : 0.55F);
    if (!saved) {
        return;
    }
    const Vector2 badge = polar(center, tau / 8.0F, radius * 0.92F);
    const float badgeRadius = radius * 0.4F;
    DrawCircleV(badge, badgeRadius, discFill);
    DrawRing(badge, badgeRadius - 2.0F, badgeRadius, 0, 360, 32, difficultyColor(*saved));
    drawDifficultyIcon(*saved, badge, badgeRadius, time);
}

static void drawQuit(const MenuButton& button, float radius, bool lit, float time) {
    const Color color = lit ? quitRed : Color{120, 100, 140, 255};
    drawButtonBase(button, radius, color, lit, time);
    const float arm = radius * 0.38F;
    const Vector2 center{button.x, button.y};
    DrawLineEx({center.x - arm, center.y - arm}, {center.x + arm, center.y + arm}, 3.0F, color);
    DrawLineEx({center.x - arm, center.y + arm}, {center.x + arm, center.y - arm}, 3.0F, color);
}

static void drawButton(const MenuButton& button, bool lit, std::optional<Difficulty> saved,
                       float time) {
    const float radius = button.radius * (lit ? 1.15F : 1.0F);
    if (button.item == MenuItem::Continue) {
        drawContinue(button, radius, lit, saved, time);
        return;
    }
    if (button.item == MenuItem::Quit) {
        drawQuit(button, radius, lit, time);
        return;
    }
    const Difficulty difficulty = newGameDifficulty(button.item).value_or(Difficulty::Normal);
    drawButtonBase(button, radius, difficultyColor(difficulty), lit, time);
    drawDifficultyIcon(difficulty, {button.x, button.y}, radius, lit ? time * 1.6F : time);
}

void drawTitleMenu(const std::vector<MenuButton>& buttons, MenuItem highlight,
                   std::optional<Difficulty> saved, float time) {
    for (const MenuButton& button : buttons) {
        drawButton(button, button.item == highlight, saved, time);
    }
}

} // namespace ley
