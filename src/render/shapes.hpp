#pragma once

#include <raylib.h>

#include "core/world.hpp"

namespace ley {

inline constexpr float tau = 6.2831853F;

Vector2 polar(Vector2 center, float angle, float radius);
float dirAngle(Dir dir);
void drawTriangleAny(Vector2 first, Vector2 second, Vector2 third, Color color);
void drawSpike(Vector2 base, float angle, float length, float width, Color color);
void drawKite(Vector2 center, float angle, float front, float back, float width, Color color);
void drawStar(Vector2 center, int points, float outer, float inner, float rotation, Color color);
void drawStarLines(Vector2 center, int points, float outer, float inner, float rotation,
                   float thick, Color color);
void drawDashedRing(Vector2 center, float radius, float thick, int dashes, float rotation,
                    Color color);
void drawSpiralArm(Vector2 center, float inner, float outer, float start, float twist, float thick,
                   Color color);
Vector2 vinePoint(Vector2 from, float angle, float length, float sway, float fraction);
void drawVine(Vector2 from, float angle, float length, float sway, float thick, Color color);
void drawChevron(Vector2 tip, float angle, float size, float thick, Color color);

} // namespace ley
