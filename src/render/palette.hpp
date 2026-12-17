#pragma once

#include <raylib.h>

#include "core/world.hpp"

namespace ley {

inline constexpr float tilePx = 32.0F;

Color elementColor(Element element);
Color tierColor(LeylineTier tier);
Color runeColor(Rune rune);
Color kindColor(Kind kind);
Color fade(Color color, float alpha);
Color mix(Color from, Color to, float amount);

void drawRune(Rune rune, Vector2 center, float size, Color color);
void drawKindIcon(Kind kind, Vector2 center, float size, Color color);
void drawKindIconFacing(Kind kind, Vector2 center, float size, Color color, Dir facing);
void drawWallIcon(Vector2 center, float size, Color color);
void drawGlow(Vector2 center, float radius, Color color);
float orbRadius(LeylineTier tier);
void drawOrb(Orb orb, Vector2 center, float scale);
void drawLock(Vector2 center, float size, Color color);
void drawArrow(Vector2 center, Dir dir, float size, Color color);

} // namespace ley
