#include "render/structures.hpp"

#include "render/heart.hpp"
#include "render/palette.hpp"
#include "render/scene.hpp"

namespace ley {

static constexpr Color shadowRed{255, 59, 92, 255};

static void drawHealth(const Structure& structure, Vector2 center) {
    const float ratio = structure.hp / structureMaxHp(structure.kind);
    if (ratio >= 0.999F) {
        return;
    }
    DrawRectangleRec({center.x - 12, center.y + 14, 24, 3}, fade(BLACK, 0.7F));
    DrawRectangleRec({center.x - 12, center.y + 14, 24 * ratio, 3}, shadowRed);
}

static void drawPlaceholder(const Structure& structure, Vector2 center) {
    const Color tint =
        structure.kind == Kind::Infuser ? elementColor(structure.tint) : kindColor(structure.kind);
    DrawCircleV(center, 13.0F, fade(BLACK, 0.55F));
    drawKindIcon(structure.kind, center, 11.0F, tint);
}

void drawStructure(const World& world, Tile tile, const Structure& structure, float time) {
    const Vector2 center = toPx(tileCenter(tile));
    switch (structure.kind) {
    case Kind::Path:
        drawConnector(world, tile, ConnectorView{0x0F, 0, 0}, time);
        break;
    case Kind::Well:
        drawWell(world, tile, structure, time);
        break;
    case Kind::Glyph:
        drawGlyph(world, structure, center, time);
        break;
    case Kind::Tower:
        drawTower(world, tile, structure, time);
        break;
    case Kind::Beacon:
        drawBeacon(structure, center, time);
        break;
    case Kind::Grower:
        drawGrower(structure, center, time);
        break;
    case Kind::Portal:
        drawPortal(structure, center, time);
        break;
    case Kind::Wall:
        drawWall(world, tile, structure, time);
        return;
    case Kind::Heart:
        drawHeart(world, tile, structure, time);
        return;
    case Kind::Mint:
    case Kind::Lab:
    case Kind::Condenser:
    case Kind::Infuser:
    case Kind::Combiner:
    case Kind::Pylon:
        drawPlaceholder(structure, center);
        break;
    }
    drawHealth(structure, center);
}

} // namespace ley
