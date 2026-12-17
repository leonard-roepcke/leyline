#include <algorithm>
#include <cmath>

#include "render/machines.hpp"
#include "render/palette.hpp"
#include "render/shapes.hpp"

namespace ley {

static void conduitIcon(Vector2 center, float size, Color color) {
    const float thick = std::max(2.0F, size * 0.34F);
    for (const Dir dir : {Dir::East, Dir::West, Dir::South}) {
        const Vector2 tip = polar(center, dirAngle(dir), size * 0.95F);
        DrawLineEx(center, tip, thick, fade(color, 0.45F));
        DrawLineEx(center, tip, std::max(1.0F, thick * 0.35F), color);
    }
    DrawPoly(center, 4, size * 0.45F, 45.0F, color);
    DrawPoly(center, 4, size * 0.22F, 45.0F, WHITE);
}

static void wellIcon(Vector2 center, float size, Color color) {
    const float thick = std::max(1.2F, size * 0.12F);
    DrawRing(center, size * 0.85F - thick, size * 0.85F, 0, 360, 28, color);
    DrawRing(center, size * 0.55F - thick * 0.7F, size * 0.55F, 0, 360, 24, fade(color, 0.6F));
    DrawCircleV(center, size * 0.25F, color);
    DrawCircleV(center, size * 0.12F, WHITE);
}

static void glyphIcon(Vector2 center, float size, Color color) {
    const float thick = std::max(1.2F, size * 0.1F);
    DrawRing(center, size * 0.8F - thick, size * 0.8F, 0, 360, 28, color);
    drawStarLines(center, 3, size * 0.48F, size * 0.24F, -tau / 4.0F, thick, color);
    for (int i = 0; i < 3; ++i) {
        DrawCircleV(polar(center, tau / 12.0F + static_cast<float>(i) * tau / 3.0F, size * 0.75F),
                    size * 0.17F, color);
    }
}

static void towerIcon(Vector2 center, float size, Color color, float facing) {
    drawStarLines(center, 4, size, size * 0.45F, tau / 8.0F, std::max(1.2F, size * 0.1F), color);
    drawKite(center, facing, size * 0.95F, size * 0.3F, size * 0.5F, color);
}

static void beaconIcon(Vector2 center, float size, Color color) {
    drawGlow(center, size * 1.2F, fade(color, 0.35F));
    for (int i = 0; i < 8; ++i) {
        const float angle = static_cast<float>(i) * tau / 8.0F;
        const float length = size * (i % 2 == 0 ? 0.6F : 0.35F);
        drawSpike(polar(center, angle, size * 0.35F), angle, length, size * 0.22F, color);
    }
    DrawCircleV(center, size * 0.3F, color);
}

static void growerIcon(Vector2 center, float size, Color color, float facing) {
    const float thick = std::max(1.5F, size * 0.16F);
    for (const float side : {-0.7F, 0.7F}) {
        drawVine(center, facing + tau / 2.0F + side, size * 0.5F, side * 0.6F, thick * 0.8F,
                 fade(color, 0.6F));
    }
    for (int i = 0; i < 3; ++i) {
        const float spread = static_cast<float>(i - 1) * 0.6F;
        const float length = size * (i == 1 ? 1.0F : 0.8F);
        drawVine(center, facing + spread, length, 0.35F, thick, color);
        DrawCircleV(vinePoint(center, facing + spread, length, 0.35F, 1.0F), thick * 0.9F, color);
    }
    DrawCircleV(center, size * 0.25F, color);
}

static void portalIcon(Vector2 center, float size, Color color, float facing) {
    const float thick = std::max(1.2F, size * 0.12F);
    DrawRing(center, size * 0.85F - thick, size * 0.85F, 0, 360, 28, color);
    for (int i = 0; i < 3; ++i) {
        drawSpiralArm(center, size * 0.1F, size * 0.75F, static_cast<float>(i) * tau / 3.0F, 2.4F,
                      thick * 1.2F, fade(color, 0.8F));
    }
    drawSpike(polar(center, facing, size * 0.8F), facing, size * 0.4F, size * 0.5F, color);
}

void drawKindIconFacing(Kind kind, Vector2 center, float size, Color color, Dir facing) {
    const float angle = dirAngle(facing);
    switch (kind) {
    case Kind::Path:
        conduitIcon(center, size, color);
        break;
    case Kind::Well:
        wellIcon(center, size, color);
        break;
    case Kind::Glyph:
        glyphIcon(center, size, color);
        break;
    case Kind::Tower:
        towerIcon(center, size, color, angle);
        break;
    case Kind::Beacon:
        beaconIcon(center, size, color);
        break;
    case Kind::Grower:
        growerIcon(center, size, color, angle);
        break;
    case Kind::Portal:
        portalIcon(center, size, color, angle);
        break;
    case Kind::Wall:
        drawWallIcon(center, size, color);
        break;
    case Kind::Heart:
        drawStar(center, 4, size * 0.8F, size * 0.3F, 0.0F, color);
        break;
    case Kind::Mint:
        drawMintIcon(center, size, color);
        break;
    case Kind::Lab:
        drawLabIcon(center, size, color);
        break;
    case Kind::Infuser:
        drawInfuserIcon(Element::Fire, center, size, color);
        break;
    case Kind::Combiner:
        drawCombinerIcon(center, size, color);
        break;
    case Kind::Condenser:
        drawCondenserIcon(center, size, color);
        break;
    case Kind::Pylon:
        drawPylonIcon(center, size, color);
        break;
    }
}

void drawItemIcon(Kind kind, Element element, Vector2 center, float size, Color color, Dir facing) {
    if (kind == Kind::Infuser) {
        drawInfuserIcon(element, center, size, color);
        return;
    }
    drawKindIconFacing(kind, center, size, color, facing);
}

Color itemColor(Kind kind, Element element) {
    return kind == Kind::Infuser ? elementColor(element) : kindColor(kind);
}

void drawKindIcon(Kind kind, Vector2 center, float size, Color color) {
    if (kind == Kind::Tower) {
        towerIcon(center, size, color, -tau / 8.0F);
        return;
    }
    drawKindIconFacing(kind, center, size, color, kind == Kind::Path ? Dir::East : Dir::North);
}

} // namespace ley
