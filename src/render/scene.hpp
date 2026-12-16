#pragma once

#include <optional>

#include <raylib.h>

#include "core/world.hpp"
#include "render/fx.hpp"
#include "render/particles.hpp"
#include "render/terrain_cache.hpp"

namespace ley {

struct Ghost {
    Placement placement;
    bool valid = false;
    bool affordable = true;
};

struct TileRange {
    int minCol = 0;
    int maxCol = 0;
    int minRow = 0;
    int maxRow = 0;
};

TileRange visibleTiles(const Camera2D& camera, Vector2 screen);
Vector2 toPx(Vec pos);
void drawScene(const World& world, const TerrainCache& cache, const Camera2D& camera,
               Vector2 screen, float time, const std::optional<Ghost>& ghost,
               const Particles& particles, const Flourishes& fx);

} // namespace ley
