#pragma once

#include <raylib.h>

#include "core/world.hpp"

namespace ley {

void drawMint(const Structure& mint, Vector2 center, float time);
void drawLab(const World& world, const Structure& lab, Vector2 center, float time);
void drawInfuser(const Structure& infuser, Vector2 center, float time);
void drawCombiner(const Structure& combiner, Vector2 center, float time);
void drawCondenser(const Structure& condenser, Vector2 center, float time);
void drawPylon(Vector2 center, float time);
void drawTiltedRing(Vector2 center, float radius, float squash, float tilt, float thick,
                    Color color);
Vector2 tiltedPoint(Vector2 center, float radius, float squash, float tilt, float angle);

void drawMintIcon(Vector2 center, float size, Color color);
void drawLabIcon(Vector2 center, float size, Color color);
void drawInfuserIcon(Element element, Vector2 center, float size, Color color);
void drawCombinerIcon(Vector2 center, float size, Color color);
void drawCondenserIcon(Vector2 center, float size, Color color);
void drawPylonIcon(Vector2 center, float size, Color color);
void drawItemIcon(Kind kind, Element element, Vector2 center, float size, Color color, Dir facing);
Color itemColor(Kind kind, Element element);

} // namespace ley
