#pragma once

#include <raylib.h>

#include <cstdint>

#include "core/connectors.hpp"
#include "core/world.hpp"

namespace ley {

struct ConnectorView {
    std::uint8_t links = 0;
    std::uint8_t exits = 0;
    std::uint8_t spill = 0;
};

void drawConnector(const World& world, Tile tile, const ConnectorView& view, float time);
void drawBridge(const Link& link, float time);
struct WellTone {
    Color own;
    Color next;
    float period;
};

void drawWell(const World& world, Tile tile, const Structure& well, float time);
void drawWellAt(const Structure& well, Vector2 center, float time, const WellTone& tone);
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
