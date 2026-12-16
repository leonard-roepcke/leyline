#pragma once

#include <vector>

#include <raylib.h>

#include "core/world.hpp"
#include "render/bloom.hpp"

namespace ley {

Grade gameGrade(const World& world, float danger);
void fillShapeRows(const std::vector<Vector2>& outline, float fromY, float toY, Color color);
std::vector<Vector2> heartOutline(Vector2 center, float size);
void drawHealthGem(const World& world, Vector2 screen, float time);
struct MenuButton;
void drawClock(const MenuButton& button, bool paused, int speed, float time, bool hovered);
void drawSoul(Vector2 center, int deadTicks, float time, float zoom);
void drawNova(Vector2 center, float age, float zoom);
void drawRespawn(const World& world, Vector2 screen, float time, bool hovered);

} // namespace ley
