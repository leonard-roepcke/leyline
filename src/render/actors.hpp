#pragma once

#include <raylib.h>

#include "core/world.hpp"
#include "render/scene.hpp"

namespace ley {

void drawOrbs(const World& world, const TileRange& range);
void drawShadow(CreatureKind kind, Vector2 center, float size, float seed, float time);
void drawCreatures(const World& world, float time);
void drawMage(const World& world, float time);
void drawMageFigure(Vector2 feet, float scale, float time);
void drawBeams(const World& world);

} // namespace ley
