#include <algorithm>
#include <array>
#include <cmath>

#include "core/random.hpp"
#include "core/walls.hpp"
#include "render/palette.hpp"
#include "render/scene.hpp"
#include "render/shapes.hpp"
#include "render/structures.hpp"

namespace ley {

static constexpr Color footShadow{0, 0, 0, 170};
static constexpr Color frontFace{9, 8, 17, 255};
static constexpr Color rimFace{70, 64, 108, 255};
static constexpr Color topFace{27, 24, 45, 255};
static constexpr Color seamDark{8, 7, 15, 255};
static constexpr Color runeViolet{176, 128, 255, 255};
static constexpr Color runeSilver{220, 214, 255, 255};
static constexpr float half = 12.5F;
static constexpr float height = 5.0F;

struct WallLook {
    Vector2 center;
    std::array<bool, 4> links;
    float health;
    float flash;
    float glow;
};

static Rectangle armRect(Vector2 center, Dir dir, float width) {
    const float reach = tilePx / 2.0F;
    switch (dir) {
    case Dir::East:
        return {center.x, center.y - width, reach, width * 2.0F};
    case Dir::West:
        return {center.x - reach, center.y - width, reach, width * 2.0F};
    case Dir::South:
        return {center.x - width, center.y, width * 2.0F, reach};
    default:
        return {center.x - width, center.y - reach, width * 2.0F, reach};
    }
}

static void fillShape(const WallLook& look, Vector2 offset, float width, Color color) {
    const Vector2 center{look.center.x + offset.x, look.center.y + offset.y};
    DrawRectangleRec({center.x - width, center.y - width, width * 2.0F, width * 2.0F}, color);
    for (const Dir dir : allDirs) {
        if (look.links[static_cast<std::size_t>(dir)]) {
            DrawRectangleRec(armRect(center, dir, width), color);
        }
    }
}

static Vector2 topCenter(const WallLook& look) {
    return {look.center.x, look.center.y - height};
}

static void drawJoints(const WallLook& look) {
    const Vector2 top = topCenter(look);
    const float edge = tilePx / 2.0F;
    if (look.links[static_cast<std::size_t>(Dir::East)]) {
        DrawLineEx({top.x + edge, top.y - half}, {top.x + edge, top.y + half}, 2.0F, seamDark);
    }
    if (look.links[static_cast<std::size_t>(Dir::South)]) {
        DrawLineEx({top.x - half, top.y + edge}, {top.x + half, top.y + edge}, 2.0F, seamDark);
    }
}

static void drawSeams(const WallLook& look) {
    const Vector2 top = topCenter(look);
    const Color conduit = fade(runeViolet, 0.2F + 0.5F * look.glow);
    for (const Dir dir : allDirs) {
        if (!look.links[static_cast<std::size_t>(dir)]) {
            continue;
        }
        const Vector2 edge = polar(top, dirAngle(dir), tilePx / 2.0F);
        DrawLineEx(polar(top, dirAngle(dir), 8.0F), edge, 3.0F, seamDark);
        DrawLineEx(polar(top, dirAngle(dir), 8.0F), edge, 1.2F, conduit);
    }
}

static void drawStuds(const WallLook& look) {
    const Vector2 top = topCenter(look);
    const float inset = half - 3.5F;
    for (const float col : {-inset, inset}) {
        for (const float row : {-inset, inset}) {
            DrawRectangleRec({top.x + col - 1.2F, top.y + row - 1.2F, 2.4F, 2.4F},
                             fade(runeSilver, 0.35F + 0.3F * look.health));
        }
    }
}

static void drawSigil(Vector2 top, int variant, Color color) {
    const auto line = [top, color](Vector2 from, Vector2 to) {
        DrawLineEx({top.x + from.x, top.y + from.y}, {top.x + to.x, top.y + to.y}, 1.6F, color);
    };
    line({0.0F, -6.0F}, {0.0F, 6.0F});
    if (variant == 0) {
        line({0.0F, -1.0F}, {-4.5F, -5.5F});
        line({0.0F, -1.0F}, {4.5F, -5.5F});
    } else if (variant == 1) {
        line({0.0F, -6.0F}, {4.0F, -2.5F});
        line({0.0F, -0.5F}, {4.0F, 3.0F});
    } else {
        line({-4.0F, -3.0F}, {4.0F, 3.0F});
        line({-4.0F, 3.0F}, {4.0F, -3.0F});
    }
}

static void drawWallRune(const WallLook& look, int variant, float time) {
    const Vector2 top = topCenter(look);
    const Color rune = mix(runeViolet, runeSilver, 0.2F + 0.5F * look.glow);
    drawGlow(top, 10.0F + 8.0F * look.glow, fade(runeViolet, 0.3F + 0.4F * look.glow));
    drawSigil(top, variant, fade(mix(rune, WHITE, 0.25F * look.glow), 0.6F + 0.4F * look.glow));
    DrawCircleV(polar(top, time * 0.5F, 7.5F), 0.9F, fade(runeSilver, 0.6F * look.glow));
}

static Vector2 crackPoint(const World& world, Tile tile, int crack, int index) {
    const Vector2 center = toPx(tileCenter(tile));
    const float angle = unitHash(world.seed, tile.col, tile.row, 40 + crack) * tau;
    const float bend = (unitHash(world.seed, tile.col, tile.row, 50 + crack * 4 + index) - 0.5F);
    const float reach = 2.0F + static_cast<float>(index) * 3.5F;
    return polar({center.x, center.y - height}, angle + bend * 0.9F, reach);
}

static void drawCracks(const World& world, Tile tile, const WallLook& look) {
    const int cracks = static_cast<int>((1.0F - look.health) * 4.0F);
    for (int crack = 0; crack < std::min(cracks, 3); ++crack) {
        Vector2 previous = crackPoint(world, tile, crack, 0);
        for (int i = 1; i < 4; ++i) {
            const Vector2 next = crackPoint(world, tile, crack, i);
            DrawLineEx(previous, next, 3.0F, fade(runeViolet, 0.18F));
            DrawLineEx(previous, next, 1.4F, seamDark);
            previous = next;
        }
    }
}

static WallLook wallLook(const World& world, Tile tile, const Structure& wall, float time) {
    WallLook look{toPx(tileCenter(tile)), {}, 0.0F, 0.0F, 0.0F};
    for (const Dir dir : allDirs) {
        look.links[static_cast<std::size_t>(dir)] = isWall(world, neighbor(tile, dir));
    }
    look.health = std::clamp(wall.hp / structureMaxHp(Kind::Wall), 0.0F, 1.0F);
    look.flash = static_cast<float>(std::max(wall.timer, 0)) / wallFlashTicks;
    const float wave =
        0.5F + 0.5F * std::sin(time * 1.6F - static_cast<float>(tile.col + tile.row) * 0.7F);
    const float flicker = look.health < 0.35F
                              ? 0.6F + 0.4F * std::sin(time * 17.0F + static_cast<float>(tile.col))
                              : 1.0F;
    look.glow = std::clamp(
        (0.35F + 0.65F * wave) * (0.25F + 0.75F * look.health) * flicker + look.flash, 0.0F, 1.0F);
    const float shake = look.flash * 1.6F * std::sin(time * 90.0F);
    look.center.x += shake;
    return look;
}

void drawWall(const World& world, Tile tile, const Structure& wall, float time) {
    const WallLook look = wallLook(world, tile, wall, time);
    fillShape(look, {1.0F, 3.0F}, half + 2.0F, footShadow);
    fillShape(look, {0.0F, 0.0F}, half, frontFace);
    fillShape(look, {0.0F, -height}, half, mix(rimFace, runeSilver, 0.6F * look.flash));
    const Color face = mix(topFace, seamDark, 0.4F * (1.0F - look.health));
    fillShape(look, {0.0F, -height}, half - 2.0F, mix(face, runeSilver, 0.35F * look.flash));
    drawJoints(look);
    drawCracks(world, tile, look);
    drawSeams(look);
    drawStuds(look);
    drawWallRune(look, static_cast<int>(hashOf(world.seed, tile.col, tile.row, 31) % 3U), time);
    if (look.flash > 0.0F) {
        drawGlow(topCenter(look), 24.0F, fade(runeSilver, 0.4F * look.flash));
    }
}

void drawWallIcon(Vector2 center, float size, Color color) {
    const float unit = size / 10.0F;
    DrawRectangleRec({center.x - 9.0F * unit, center.y - 2.0F * unit, 18.0F * unit, 9.0F * unit},
                     color);
    for (int i = 0; i < 3; ++i) {
        const float left = center.x - 9.0F * unit + static_cast<float>(i) * 7.0F * unit;
        DrawRectangleRec({left, center.y - 6.5F * unit, 4.0F * unit, 5.0F * unit}, color);
    }
    const Vector2 rune{center.x, center.y + 2.5F * unit};
    DrawPoly(rune, 4, 3.2F * unit, 45.0F, mix(color, BLACK, 0.75F));
    DrawCircleV(rune, 1.2F * unit, color);
}

} // namespace ley
