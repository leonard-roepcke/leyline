#pragma once

#include <raylib.h>

#include "core/world.hpp"

namespace ley {

Dir beltEntry(const World& world, Tile tile, const Structure& path);
void drawBelt(const World& world, Tile tile, const Structure& path, float time);
void drawWell(const Structure& well, Vector2 center, float time);
void drawRuneCircle(const Recipe& recipe, Vector2 center, float radius, float spin, Color tint);
void drawGlyph(const World& world, const Structure& glyph, Vector2 center, float time);
void drawTower(const World& world, Tile tile, const Structure& tower, float time);
void drawTowerRange(const World& world, Tile tile, const Structure& tower, float time);
void drawBeacon(const Structure& beacon, Vector2 center, float time);
void drawGrower(const Structure& grower, Vector2 center, float time);
void drawPortal(const Structure& portal, Vector2 center, float time);
void drawWall(const World& world, Tile tile, const Structure& wall, float time);
void drawStructure(const World& world, Tile tile, const Structure& structure, float time);

} // namespace ley
