#pragma once

#include <vector>

#include <raylib.h>
#include <rlgl.h>

namespace ley {

inline constexpr Color titleViolet{122, 92, 255, 255};
inline constexpr Color titleGold{255, 214, 120, 255};
inline constexpr Color titleCyan{79, 227, 255, 255};

float hashed(int index, int salt);
float cycle(float value);
void drawDot(Vector2 center, float radius, Color color);

struct IslandShape {
    Vector2 center;
    float radiusX;
    float radiusY;
    float depth;
    int seed;
};

std::vector<Vector2> islandRim(const IslandShape& shape);
Vector2 onSurface(const IslandShape& shape, float across, float along);
void drawIslandBody(const IslandShape& shape, Color rock, Color rim, float time);
void drawIslandTop(const IslandShape& shape, Color ground, Color rim);
IslandShape mainIslandShape(float time);
Vector2 titleBeaconSpot(const IslandShape& shape);
void drawMainIsland(float time);
void drawSigil(Vector2 center, float radius, float time);

template <typename Draw> void drawScaledAt(Vector2 at, float scale, const Draw& draw) {
    rlPushMatrix();
    rlTranslatef(at.x, at.y, 0.0F);
    rlScalef(scale, scale, 1.0F);
    draw();
    rlPopMatrix();
}

} // namespace ley
