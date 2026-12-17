#pragma once

#include <optional>

#include <raylib.h>

#include "core/world.hpp"
#include "render/menu.hpp"
#include "render/terrain_cache.hpp"

namespace ley {

struct Ui {
    std::optional<int> slot = 0;
    Dir dir = Dir::East;
    float zoom = 1.0F;
};

bool slotUnlocked(const World& world, int index);
void drawHud(const World& world, const TerrainCache& cache, const Ui& ui, Vector2 screen,
             float time, Vector2 mouse);
void drawKeyCap(KeyCap key, Vector2 center, float height, Color color);

} // namespace ley
