#pragma once

#include "core/world.hpp"
#include "render/scene.hpp"

namespace ley {

void drawOrbs(const World& world, const TileRange& range);
void drawCreatures(const World& world, float time);
void drawBeams(const World& world);

} // namespace ley
