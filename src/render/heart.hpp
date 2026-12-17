#pragma once

#include <raylib.h>

#include "core/world.hpp"
#include "render/fx.hpp"
#include "render/scene.hpp"

namespace ley {

inline constexpr Color heartGold{255, 214, 120, 255};
inline constexpr Color heartWhite{255, 246, 222, 255};

void drawHeartAura(const World& world, float time);
void drawHeart(const World& world, Tile tile, const Structure& heart, float time);
void drawHeartGhost(const World& world, float time);
void drawElementSigil(Element element, Vector2 center, float size, float alpha);
void drawDemandBadge(const Demand& demand, Vector2 center, float radius, float time);
void drawEssenceCrystal(Vector2 center, float size, Color color);
void drawFlourishes(const Flourishes& fx);
void drawShard(Vector2 center, float size, float angle, bool filled, float time);
void drawHeartShards(const World& world, Vector2 center, float time);
void drawShardHud(const World& world, Vector2 screen, float time);
void drawShatter(const Flourish& item);
void drawUnlock(const Flourish& item);
void drawVitality(const World& world, const TileRange& range, float time);

} // namespace ley
