#include "render/palette.hpp"

#include <cmath>
#include <initializer_list>

namespace ley {

Color elementColor(Element element) {
    constexpr Color table[] = {
        {79, 227, 255, 255},  {255, 138, 61, 255},  {61, 139, 255, 255},  {214, 160, 92, 255},
        {150, 255, 214, 255}, {240, 240, 255, 255}, {255, 70, 40, 255},   {255, 243, 106, 255},
        {90, 255, 138, 255},  {150, 214, 255, 255}, {209, 140, 255, 255},
    };
    return table[static_cast<int>(element)];
}

Color tierColor(LeylineTier tier) {
    constexpr Color table[] = {{79, 160, 255, 255}, {255, 80, 90, 255}, {255, 200, 80, 255}};
    return table[static_cast<int>(tier)];
}

Color runeColor(Rune rune) {
    switch (rune) {
    case Rune::Fire:
        return elementColor(Element::Fire);
    case Rune::Water:
        return elementColor(Element::Water);
    case Rune::Earth:
        return elementColor(Element::Earth);
    case Rune::Air:
        return elementColor(Element::Air);
    case Rune::Amplify:
        return {255, 211, 90, 255};
    case Rune::Invert:
        return {255, 122, 217, 255};
    case Rune::Filter:
        return {90, 230, 200, 255};
    case Rune::Delay:
        return {150, 160, 210, 255};
    default:
        return {180, 140, 255, 255};
    }
}

Color kindColor(Kind kind) {
    constexpr Color table[] = {
        {150, 200, 255, 255}, {79, 227, 255, 255},  {255, 150, 220, 255}, {255, 104, 72, 255},
        {255, 214, 120, 255}, {90, 255, 138, 255},  {190, 110, 255, 255}, {196, 186, 240, 255},
        {255, 236, 190, 255}, {255, 200, 80, 255},  {120, 255, 230, 255}, {255, 80, 90, 255},
        {255, 170, 90, 255},  {200, 140, 255, 255}, {170, 210, 255, 255},
    };
    return table[static_cast<int>(kind)];
}

Color fade(Color color, float alpha) {
    return ColorAlpha(color, alpha * static_cast<float>(color.a) / 255.0F);
}

Color mix(Color from, Color to, float amount) {
    const auto lerp = [amount](unsigned char left, unsigned char right) {
        return static_cast<unsigned char>(static_cast<float>(left) +
                                          (static_cast<float>(right) - static_cast<float>(left)) *
                                              amount);
    };
    return {lerp(from.r, to.r), lerp(from.g, to.g), lerp(from.b, to.b), lerp(from.a, to.a)};
}

static void polyline(Vector2 center, float size, std::initializer_list<Vector2> points,
                     Color color) {
    const float thick = std::max(1.5F, size * 0.16F);
    const Vector2* previous = nullptr;
    for (const Vector2& point : points) {
        if (previous != nullptr) {
            DrawLineEx({center.x + previous->x * size, center.y + previous->y * size},
                       {center.x + point.x * size, center.y + point.y * size}, thick, color);
        }
        previous = &point;
    }
}

static void drawElementRune(Rune rune, Vector2 center, float size, Color color) {
    switch (rune) {
    case Rune::Fire:
        polyline(center, size,
                 {{-0.5F, 0.85F},
                  {-0.75F, 0.15F},
                  {-0.45F, -0.5F},
                  {-0.25F, -0.05F},
                  {0, -1},
                  {0.25F, -0.05F},
                  {0.45F, -0.5F},
                  {0.75F, 0.15F},
                  {0.5F, 0.85F},
                  {-0.5F, 0.85F}},
                 color);
        break;
    case Rune::Water:
        polyline(center, size, {{0, -1}, {0.6F, 0.1F}}, color);
        polyline(center, size, {{0, -1}, {-0.6F, 0.1F}}, color);
        DrawRing({center.x, center.y + size * 0.35F}, size * 0.5F, size * 0.66F, 0, 180, 16, color);
        break;
    case Rune::Earth:
        polyline(center, size,
                 {{-0.7F, -0.7F}, {0.7F, -0.7F}, {0.7F, 0.7F}, {-0.7F, 0.7F}, {-0.7F, -0.7F}},
                 color);
        polyline(center, size, {{-0.7F, 0}, {0.7F, 0}}, color);
        break;
    default:
        for (const float row : {-0.5F, 0.0F, 0.5F}) {
            polyline(center, size,
                     {{-0.8F, row}, {-0.3F, row - 0.2F}, {0.3F, row + 0.2F}, {0.8F, row}}, color);
        }
        break;
    }
}

static void drawFlowRune(Rune rune, Vector2 center, float size, Color color) {
    switch (rune) {
    case Rune::Split:
        polyline(center, size, {{0, 0.9F}, {0, 0}, {-0.7F, -0.8F}}, color);
        polyline(center, size, {{0, 0}, {0.7F, -0.8F}}, color);
        break;
    case Rune::Merge:
        polyline(center, size, {{0, -0.9F}, {0, 0}, {-0.7F, 0.8F}}, color);
        polyline(center, size, {{0, 0}, {0.7F, 0.8F}}, color);
        break;
    case Rune::Amplify:
        DrawRing(center, size * 0.25F, size * 0.4F, 0, 360, 20, color);
        DrawRing(center, size * 0.75F, size * 0.9F, 0, 360, 28, color);
        break;
    case Rune::Filter:
        polyline(center, size, {{-0.9F, -0.8F}, {0.9F, -0.8F}, {0.2F, 0.1F}, {0.2F, 0.9F}}, color);
        polyline(center, size, {{-0.9F, -0.8F}, {-0.2F, 0.1F}, {-0.2F, 0.9F}}, color);
        break;
    case Rune::Delay:
        polyline(center, size,
                 {{-0.7F, -0.9F}, {0.7F, -0.9F}, {-0.7F, 0.9F}, {0.7F, 0.9F}, {-0.7F, -0.9F}},
                 color);
        break;
    default:
        polyline(center, size, {{-0.4F, 0.9F}, {-0.4F, -0.9F}, {-0.8F, -0.4F}}, color);
        polyline(center, size, {{0.4F, -0.9F}, {0.4F, 0.9F}, {0.8F, 0.4F}}, color);
        break;
    }
}

void drawRune(Rune rune, Vector2 center, float size, Color color) {
    if (rune == Rune::None) {
        return;
    }
    if (rune == Rune::Fire || rune == Rune::Water || rune == Rune::Earth || rune == Rune::Air) {
        drawElementRune(rune, center, size, color);
        return;
    }
    drawFlowRune(rune, center, size, color);
}

void drawGlow(Vector2 center, float radius, Color color) {
    DrawCircleGradient(static_cast<int>(center.x), static_cast<int>(center.y), radius, color,
                       fade(color, 0.0F));
}

static void drawGoldSparkle(Vector2 center, float radius) {
    const auto time = static_cast<float>(GetTime());
    const float twinkle = 0.6F + 0.4F * std::sin(time * 7.0F + center.x * 0.05F);
    const float reach = radius * (1.5F + 0.5F * twinkle);
    const Color shine = fade(WHITE, 0.85F * twinkle);
    DrawLineEx({center.x - reach, center.y}, {center.x + reach, center.y}, 1.2F, shine);
    DrawLineEx({center.x, center.y - reach}, {center.x, center.y + reach}, 1.2F, shine);
}

float orbRadius(LeylineTier tier) {
    constexpr float table[] = {3.4F, 4.6F, 5.8F};
    return table[static_cast<int>(tier)];
}

void drawOrb(Orb orb, Vector2 center, float scale) {
    const LeylineTier tier = orbTier(orb);
    const float radius = orbRadius(tier) * scale;
    const Color color = elementColor(orb.element);
    const Color halo = tierColor(tier);
    drawGlow(center, radius * 2.8F, fade(mix(color, halo, 0.4F), 0.45F));
    if (tier != LeylineTier::Blue) {
        const float ring = radius + 1.6F * scale;
        DrawRing(center, ring - 1.2F * scale, ring + 0.4F * scale, 0, 360, 20, halo);
    } else {
        DrawRing(center, radius, radius + 0.9F * scale, 0, 360, 16, fade(halo, 0.7F));
    }
    DrawCircleV(center, radius, color);
    DrawCircleV(center, radius * 0.45F, mix(color, WHITE, 0.8F));
    if (tier == LeylineTier::Gold) {
        drawGoldSparkle(center, radius);
    }
}

void drawLock(Vector2 center, float size, Color color) {
    DrawRectangleRounded({center.x - size * 0.6F, center.y - size * 0.1F, size * 1.2F, size}, 0.3F,
                         6, color);
    DrawRing({center.x, center.y - size * 0.1F}, size * 0.32F, size * 0.48F, 180, 360, 12, color);
}

void drawArrow(Vector2 center, Dir dir, float size, Color color) {
    const float dx = static_cast<float>(dirCol(dir));
    const float dy = static_cast<float>(dirRow(dir));
    const Vector2 tip{center.x + dx * size, center.y + dy * size};
    const Vector2 left{center.x - dy * size * 0.6F, center.y + dx * size * 0.6F};
    const Vector2 right{center.x + dy * size * 0.6F, center.y - dx * size * 0.6F};
    DrawLineEx(left, tip, 2.0F, color);
    DrawLineEx(right, tip, 2.0F, color);
}

} // namespace ley
