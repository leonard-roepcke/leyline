#include <cmath>

#include "render/palette.hpp"

namespace ley {

static void diamond(Vector2 center, float width, float height, Color color) {
    const Vector2 top{center.x, center.y - height};
    const Vector2 bottom{center.x, center.y + height};
    const Vector2 left{center.x - width, center.y};
    const Vector2 right{center.x + width, center.y};
    DrawTriangle(top, left, right, color);
    DrawTriangle(left, bottom, right, color);
}

static void sprout(Vector2 center, float size, Color color) {
    const float thick = std::max(1.5F, size * 0.14F);
    DrawLineEx({center.x, center.y + size * 0.8F}, {center.x, center.y - size * 0.4F}, thick,
               color);
    DrawLineEx({center.x, center.y}, {center.x - size * 0.6F, center.y - size * 0.5F}, thick,
               color);
    DrawLineEx({center.x, center.y - size * 0.2F}, {center.x + size * 0.6F, center.y - size * 0.8F},
               thick, color);
    DrawCircleV({center.x - size * 0.6F, center.y - size * 0.5F}, size * 0.18F, color);
    DrawCircleV({center.x + size * 0.6F, center.y - size * 0.8F}, size * 0.18F, color);
}

void drawKindIcon(Kind kind, Vector2 center, float size, Color color) {
    const float thick = std::max(1.5F, size * 0.14F);
    switch (kind) {
    case Kind::Path:
        DrawRectangleRounded({center.x - size, center.y - size * 0.3F, size * 2, size * 0.6F}, 0.5F,
                             6, fade(color, 0.35F));
        drawArrow({center.x + size * 0.2F, center.y}, Dir::East, size * 0.4F, color);
        break;
    case Kind::Well:
        DrawPolyLinesEx(center, 6, size * 0.85F, 30, thick, color);
        DrawCircleV(center, size * 0.3F, color);
        break;
    case Kind::Glyph:
        DrawRectangleRoundedLinesEx(
            {center.x - size * 0.8F, center.y - size * 0.8F, size * 1.6F, size * 1.6F}, 0.3F, 6,
            thick, color);
        for (int i = 0; i < recipeCells; ++i) {
            DrawCircleV({center.x + static_cast<float>(i % 3 - 1) * size * 0.45F,
                         center.y + static_cast<float>(i / 3 - 1) * size * 0.45F},
                        size * 0.1F, color);
        }
        break;
    case Kind::Tower:
        DrawCircleLinesV(center, size * 0.85F, color);
        diamond(center, size * 0.35F, size * 0.6F, color);
        break;
    case Kind::Beacon:
        drawGlow(center, size * 1.2F, fade(color, 0.4F));
        diamond(center, size * 0.3F, size * 0.9F, color);
        break;
    case Kind::Grower:
        sprout(center, size, color);
        break;
    case Kind::Portal:
        DrawRing(center, size * 0.6F, size * 0.85F, 0, 360, 28, color);
        DrawRing(center, size * 0.2F, size * 0.32F, 0, 360, 16, fade(color, 0.7F));
        break;
    }
}

} // namespace ley
