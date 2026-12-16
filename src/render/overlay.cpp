#include "render/overlay.hpp"

#include <algorithm>
#include <cmath>

#include "render/layout.hpp"
#include "render/menu.hpp"
#include "render/palette.hpp"
#include "render/shapes.hpp"

namespace ley {

static constexpr Color bloodRed{200, 20, 48, 255};
static constexpr Color heartRed{255, 59, 92, 255};
static constexpr Color gold{255, 214, 120, 255};
static constexpr Color backdrop{11, 9, 20, 235};

static float deadSeconds(const World& world) {
    return static_cast<float>(world.deadTicks) / ticksPerSecond;
}

Grade gameGrade(const World& world, float danger) {
    if (!playerDead(world)) {
        return {0.0F, fade(bloodRed, danger * 0.55F)};
    }
    const float seconds = deadSeconds(world);
    const float settle = std::clamp(seconds / 1.2F, 0.0F, 1.0F);
    const Color edge = mix(bloodRed, BLACK, std::clamp(seconds / 4.0F, 0.0F, 1.0F));
    return {0.85F * settle, fade(edge, 0.45F + 0.4F * settle)};
}

static std::vector<float> rowCrossings(const std::vector<Vector2>& outline, float row) {
    std::vector<float> crossings;
    for (std::size_t i = 0; i < outline.size(); ++i) {
        const Vector2 from = outline[i];
        const Vector2 to = outline[(i + 1) % outline.size()];
        if ((from.y <= row) == (to.y <= row)) {
            continue;
        }
        crossings.push_back(from.x + (row - from.y) / (to.y - from.y) * (to.x - from.x));
    }
    std::ranges::sort(crossings);
    return crossings;
}

void fillShapeRows(const std::vector<Vector2>& outline, float fromY, float toY, Color color) {
    for (float row = std::floor(fromY); row < toY; row += 1.0F) {
        const std::vector<float> crossings = rowCrossings(outline, row + 0.5F);
        for (std::size_t i = 0; i + 1 < crossings.size(); i += 2) {
            DrawRectangleRec({crossings[i], row, crossings[i + 1] - crossings[i], 1.0F}, color);
        }
    }
}

std::vector<Vector2> heartOutline(Vector2 center, float size) {
    constexpr int points = 48;
    std::vector<Vector2> outline;
    for (int i = 0; i < points; ++i) {
        const float angle = static_cast<float>(i) * tau / points;
        const float sine = std::sin(angle);
        const float across = 16.0F * sine * sine * sine;
        const float down = 13.0F * std::cos(angle) - 5.0F * std::cos(2.0F * angle) -
                           2.0F * std::cos(3.0F * angle) - std::cos(4.0F * angle);
        outline.push_back({center.x + across * size / 17.0F, center.y - down * size / 17.0F});
    }
    return outline;
}

static void traceOutline(const std::vector<Vector2>& outline, float thick, Color color) {
    for (std::size_t i = 0; i < outline.size(); ++i) {
        DrawLineEx(outline[i], outline[(i + 1) % outline.size()], thick, color);
    }
}

void drawHealthGem(const World& world, Vector2 screen, float time) {
    const Rectangle first = hotbarRect(0, screen);
    const Vector2 center{first.x - 62.0F, first.y + first.height / 2.0F};
    const float ratio = std::clamp(world.playerHp / playerMaxHp, 0.0F, 1.0F);
    const float beat = ratio < 0.35F ? 0.5F + 0.5F * std::sin(time * 9.0F) : 0.0F;
    const float size = 21.0F * (1.0F + beat * 0.08F);
    DrawCircleV(center, 36.0F, backdrop);
    DrawRing(center, 35.0F, 36.5F, 0, 360, 48, {42, 42, 72, 255});
    drawGlow(center, 44.0F + beat * 10.0F, fade(heartRed, 0.18F + ratio * 0.12F + beat * 0.3F));
    const std::vector<Vector2> outline = heartOutline({center.x, center.y + 1.0F}, size);
    const float top = center.y - size * 0.8F;
    const float bottom = center.y + size * 1.05F;
    const float level = bottom - (bottom - top) * ratio;
    fillShapeRows(outline, top, level, {40, 14, 30, 255});
    fillShapeRows(outline, level, bottom, mix(heartRed, WHITE, beat * 0.3F));
    traceOutline(outline, 1.6F, fade(mix(heartRed, WHITE, 0.4F), 0.9F));
    DrawCircleV({center.x - size * 0.42F, center.y - size * 0.3F}, size * 0.12F,
                fade(WHITE, 0.55F * ratio));
}

static void drawPauseBars(Vector2 center, float size, Color color) {
    for (const float side : {-1.0F, 1.0F}) {
        DrawRectangleRounded({center.x + side * size * 0.35F - size * 0.16F, center.y - size * 0.5F,
                              size * 0.32F, size},
                             0.4F, 4, color);
    }
}

static void drawPlayArrows(Vector2 center, float size, int count, Color color) {
    const float width = size * 0.55F;
    const float span = width * static_cast<float>(count) * 0.72F;
    for (int i = 0; i < count; ++i) {
        const float left = center.x - span / 2.0F + static_cast<float>(i) * width * 0.72F;
        drawTriangleAny({left, center.y - size * 0.42F}, {left, center.y + size * 0.42F},
                        {left + width, center.y}, color);
    }
}

void drawClock(const MenuButton& button, bool paused, int speed, float time, bool hovered) {
    const Vector2 center{button.x, button.y};
    const Color tint = paused ? Color{180, 160, 255, 255} : mix(gold, WHITE, 0.3F);
    const float pulse = paused ? 0.6F + 0.4F * std::sin(time * 3.0F) : 1.0F;
    DrawCircleV(center, button.radius, backdrop);
    DrawRing(center, button.radius - 1.5F, button.radius, 0, 360, 36,
             hovered ? tint : Color{42, 42, 72, 255});
    if (paused) {
        drawGlow(center, button.radius * 1.6F, fade(tint, 0.25F * pulse));
        drawPauseBars(center, button.radius * 0.75F, fade(tint, pulse));
        return;
    }
    const int count = speed >= 4 ? 3 : speed >= 2 ? 2 : 1;
    drawPlayArrows(center, button.radius * (count == 1 ? 0.8F : 0.62F), count, tint);
}

static constexpr Color soulColor{220, 226, 255, 255};

static void drawSoulMotes(Vector2 soul, float scale, float strength, float time) {
    for (int i = 0; i < 6; ++i) {
        const float phase = std::fmod(time * 0.8F + static_cast<float>(i) / 6.0F, 1.0F);
        const Vector2 mote{soul.x + std::sin(phase * 9.0F + static_cast<float>(i)) * 7.0F * scale,
                           soul.y + (14.0F - phase * 40.0F) * scale};
        DrawCircleV(mote, 2.4F * scale * (1.0F - phase),
                    fade(soulColor, 0.8F * strength * (1.0F - phase)));
    }
}

void drawSoul(Vector2 center, int deadTicks, float time, float zoom) {
    const float seconds = static_cast<float>(deadTicks) / ticksPerSecond;
    const float rise = std::min(seconds, 3.0F) * 14.0F * zoom;
    const float strength = std::clamp(1.0F - seconds / 8.0F, 0.4F, 1.0F);
    const Vector2 soul{center.x + std::sin(time * 2.3F) * 4.0F * zoom, center.y - rise};
    DrawRing(center, 10.0F * zoom, 11.5F * zoom, 0, 360, 32, fade(soulColor, 0.3F * strength));
    drawSoulMotes(soul, zoom, strength, time);
    drawGlow(soul, 40.0F * zoom, fade(soulColor, 0.45F * strength));
    drawKite(soul, -tau / 4.0F, 16.0F * zoom, 7.0F * zoom, 13.0F * zoom,
             fade(soulColor, 0.7F * strength));
    DrawCircleV({soul.x, soul.y + zoom}, 4.0F * zoom, fade(WHITE, strength));
}

void drawNova(Vector2 center, float age, float zoom) {
    constexpr float duration = 1.1F;
    if (age >= duration) {
        return;
    }
    const float phase = age / duration;
    const float ease = 1.0F - (1.0F - phase) * (1.0F - phase);
    const float radius = 10.0F * tilePx * zoom * ease;
    const float alpha = 1.0F - phase;
    drawGlow(center, radius * 0.9F + 40.0F, fade(gold, 0.35F * alpha));
    DrawRing(center, std::max(0.0F, radius - 10.0F * alpha), radius, 0, 360, 96,
             fade(mix(gold, WHITE, 0.4F), alpha));
    DrawRing(center, radius * 0.7F, radius * 0.7F + 2.0F, 0, 360, 96, fade(gold, 0.5F * alpha));
}

static void drawRipples(Vector2 center, float radius, float time) {
    for (int i = 0; i < 3; ++i) {
        const float shifted = time * 0.6F + static_cast<float>(i) / 3.0F;
        const float phase = shifted - std::floor(shifted);
        const float ring = radius * (1.0F + phase * 0.9F);
        DrawRing(center, ring - 1.2F, ring + 1.2F, 0, 360, 64, fade(gold, 0.5F * (1 - phase)));
    }
}

static void drawRisingFlame(Vector2 center, float radius, float time, float bright) {
    const float lift = std::sin(time * 3.0F) * radius * 0.05F;
    const Vector2 flame{center.x, center.y - radius * 0.08F + lift};
    drawStar(center, 8, radius * 0.62F, radius * 0.24F, time * 0.4F, fade(gold, 0.55F * bright));
    drawStar(center, 8, radius * 0.44F, radius * 0.2F, -time * 0.6F, fade(gold, 0.85F * bright));
    const float flicker = 1.0F + 0.08F * std::sin(time * 13.0F);
    drawKite(flame, -tau / 4.0F, radius * 0.5F * flicker, radius * 0.22F, radius * 0.36F,
             fade(mix(gold, WHITE, 0.3F), bright));
    drawKite(flame, -tau / 4.0F, radius * 0.3F * flicker, radius * 0.12F, radius * 0.18F,
             fade(WHITE, bright));
    for (int i = 0; i < 2; ++i) {
        const float shifted = time * 0.7F + static_cast<float>(i) * 0.5F;
        const float phase = shifted - std::floor(shifted);
        const Vector2 tip{center.x, center.y - radius * (0.55F + phase * 0.35F)};
        drawChevron(tip, -tau / 4.0F, radius * 0.16F, 2.5F, fade(gold, bright * (1 - phase)));
    }
}

void drawRespawn(const World& world, Vector2 screen, float time, bool hovered) {
    const MenuButton button = respawnButton(screen.x, screen.y);
    const float charge = std::clamp(deadSeconds(world) / 2.0F, 0.0F, 1.0F);
    const bool ready = charge >= 1.0F;
    const float appear = std::clamp(deadSeconds(world) / 0.8F, 0.0F, 1.0F);
    const float pulse = ready ? 0.5F + 0.5F * std::sin(time * 4.0F) : 0.0F;
    const float radius = button.radius * (hovered && ready ? 1.12F : 1.0F) * (0.8F + 0.2F * appear);
    const Vector2 center{button.x, button.y};
    drawGlow(center, radius * (2.2F + pulse * 0.4F), fade(gold, appear * (0.1F + 0.25F * charge)));
    DrawCircleV(center, radius, fade(backdrop, appear));
    if (ready) {
        drawRipples(center, radius, time);
    }
    DrawRing(center, radius - 6.0F, radius - 1.0F, 0, 360, 64, fade(gold, 0.15F * appear));
    DrawRing(center, radius - 6.0F, radius - 1.0F, -90.0F, -90.0F + 360.0F * charge, 64,
             fade(mix(gold, WHITE, pulse * 0.4F), appear));
    const float bright = appear * (ready ? 0.85F + 0.15F * pulse : 0.3F + 0.3F * charge);
    drawRisingFlame(center, radius, time, hovered && ready ? 1.0F : bright);
}

} // namespace ley
