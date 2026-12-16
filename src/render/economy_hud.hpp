#pragma once

#include <raylib.h>

#include "core/world.hpp"
#include "render/fx.hpp"

namespace ley {

Vector2 essenceIcon(Vector2 screen);
void drawDigits(int value, Vector2 topLeft, float height, Color color);
void drawEssencePanel(const World& world, const Counter& counter, Vector2 screen, float time);
void drawEssenceSparks(const Flourishes& fx, const Camera2D& camera, Vector2 screen);
void drawSlotEconomy(const World& world, Kind kind, Rectangle rect);

} // namespace ley
