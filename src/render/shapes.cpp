#include "render/shapes.hpp"

#include <algorithm>
#include <cmath>

namespace ley {

Vector2 polar(Vector2 center, float angle, float radius) {
    return {center.x + std::cos(angle) * radius, center.y + std::sin(angle) * radius};
}

float dirAngle(Dir dir) {
    return static_cast<float>(static_cast<int>(dir)) * tau / 4.0F;
}

void drawTriangleAny(Vector2 first, Vector2 second, Vector2 third, Color color) {
    const float cross =
        (second.x - first.x) * (third.y - first.y) - (second.y - first.y) * (third.x - first.x);
    if (cross > 0.0F) {
        DrawTriangle(first, third, second, color);
        return;
    }
    DrawTriangle(first, second, third, color);
}

void drawSpike(Vector2 base, float angle, float length, float width, Color color) {
    const float side = angle + tau / 4.0F;
    drawTriangleAny(polar(base, angle, length), polar(base, side, width / 2.0F),
                    polar(base, side, -width / 2.0F), color);
}

void drawKite(Vector2 center, float angle, float front, float back, float width, Color color) {
    const Vector2 tip = polar(center, angle, front);
    const Vector2 tail = polar(center, angle, -back);
    const Vector2 left = polar(center, angle + tau / 4.0F, width / 2.0F);
    const Vector2 right = polar(center, angle - tau / 4.0F, width / 2.0F);
    drawTriangleAny(tip, left, right, color);
    drawTriangleAny(tail, left, right, color);
}

static Vector2 starPoint(Vector2 center, int points, float outer, float inner, float rotation,
                         int index) {
    const float angle = rotation + static_cast<float>(index) * tau / static_cast<float>(points * 2);
    return polar(center, angle, index % 2 == 0 ? outer : inner);
}

void drawStar(Vector2 center, int points, float outer, float inner, float rotation, Color color) {
    for (int i = 0; i < points * 2; ++i) {
        drawTriangleAny(center, starPoint(center, points, outer, inner, rotation, i),
                        starPoint(center, points, outer, inner, rotation, i + 1), color);
    }
}

void drawStarLines(Vector2 center, int points, float outer, float inner, float rotation,
                   float thick, Color color) {
    for (int i = 0; i < points * 2; ++i) {
        DrawLineEx(starPoint(center, points, outer, inner, rotation, i),
                   starPoint(center, points, outer, inner, rotation, i + 1), thick, color);
    }
}

void drawDashedRing(Vector2 center, float radius, float thick, int dashes, float rotation,
                    Color color) {
    const float step = 360.0F / static_cast<float>(dashes);
    const float start = rotation * 360.0F / tau;
    const int segments = std::max(2, 96 / dashes);
    for (int i = 0; i < dashes; ++i) {
        const float from = start + static_cast<float>(i) * step;
        DrawRing(center, radius - thick / 2.0F, radius + thick / 2.0F, from, from + step * 0.55F,
                 segments, color);
    }
}

void drawSpiralArm(Vector2 center, float inner, float outer, float start, float twist, float thick,
                   Color color) {
    constexpr int steps = 7;
    Vector2 previous = polar(center, start, outer);
    for (int i = 1; i <= steps; ++i) {
        const float fraction = static_cast<float>(i) / steps;
        const Vector2 next =
            polar(center, start + twist * fraction, outer + (inner - outer) * fraction);
        DrawLineEx(previous, next, thick * (1.0F - fraction * 0.6F), color);
        previous = next;
    }
}

Vector2 vinePoint(Vector2 from, float angle, float length, float sway, float fraction) {
    const float bend = angle + sway * std::sin(fraction * 3.4F);
    return polar(from, bend, length * fraction);
}

void drawVine(Vector2 from, float angle, float length, float sway, float thick, Color color) {
    constexpr int steps = 5;
    Vector2 previous = from;
    for (int i = 1; i <= steps; ++i) {
        const float fraction = static_cast<float>(i) / steps;
        const Vector2 next = vinePoint(from, angle, length, sway, fraction);
        DrawLineEx(previous, next, std::max(1.0F, thick * (1.0F - fraction * 0.6F)), color);
        previous = next;
    }
}

void drawChevron(Vector2 tip, float angle, float size, float thick, Color color) {
    const Vector2 left = polar(tip, angle + tau * 0.375F, size);
    const Vector2 right = polar(tip, angle - tau * 0.375F, size);
    DrawLineEx(left, tip, thick, color);
    DrawLineEx(right, tip, thick, color);
}

} // namespace ley
