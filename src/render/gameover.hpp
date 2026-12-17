#pragma once

#include <raylib.h>

#include "core/world.hpp"
#include "render/bloom.hpp"

namespace ley {

Grade gameOverGrade(float age);
void drawGameOver(const World& world, Vector2 screen, float age, float time, Vector2 mouse);

} // namespace ley
