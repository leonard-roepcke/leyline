#include <cmath>

#include "render/actors.hpp"
#include "render/palette.hpp"
#include "render/shapes.hpp"
#include "render/structures.hpp"
#include "render/title.hpp"
#include "render/title_parts.hpp"

namespace ley {

static void drawSky(Vector2 screen) {
    const int width = static_cast<int>(screen.x);
    const int height = static_cast<int>(screen.y);
    DrawRectangleGradientV(0, 0, width, height, {12, 8, 30, 255}, {2, 2, 8, 255});
}

static Camera2D titleCamera(Vector2 screen) {
    Camera2D camera{};
    camera.offset = {screen.x / 2.0F, screen.y / 2.0F};
    camera.target = {titleWidth / 2.0F, titleHeight / 2.0F};
    camera.zoom = titleScale(screen.x, screen.y);
    return camera;
}

static void drawNebula() {
    drawGlow({1180.0F, 230.0F}, 640.0F, fade(titleViolet, 0.12F));
    drawGlow({300.0F, 640.0F}, 520.0F, fade(titleCyan, 0.05F));
    drawGlow({1350.0F, 760.0F}, 420.0F, fade({255, 122, 217, 255}, 0.05F));
    drawGlow({420.0F, 160.0F}, 380.0F, fade({90, 60, 200, 255}, 0.08F));
    const IslandShape island = mainIslandShape(0.0F);
    drawGlow({island.center.x, island.center.y + 60.0F}, 560.0F, fade(titleViolet, 0.12F));
    drawGlow(titleBeaconSpot(island), 380.0F, fade(titleGold, 0.12F));
}

static void bakeSky(const RenderTexture2D& target) {
    const Vector2 size{static_cast<float>(target.texture.width),
                       static_cast<float>(target.texture.height)};
    BeginTextureMode(target);
    drawSky(size);
    BeginMode2D(titleCamera(size));
    drawNebula();
    EndMode2D();
    EndTextureMode();
}

TitleArt loadTitleArt(int width, int height) {
    TitleArt art{LoadRenderTexture(width, height)};
    bakeSky(art.sky);
    return art;
}

TitleArt resizeTitleArt(TitleArt art, int width, int height) {
    if (art.sky.texture.width == width && art.sky.texture.height == height) {
        return art;
    }
    unloadTitleArt(art);
    return loadTitleArt(width, height);
}

void unloadTitleArt(const TitleArt& art) {
    UnloadRenderTexture(art.sky);
}

static void drawStarLayer(Vector2 screen, float time, int layer) {
    const int count = 90 - layer * 25;
    const float speed = 2.0F + static_cast<float>(layer) * 5.0F;
    for (int i = 0; i < count; ++i) {
        const int index = i + layer * 1000;
        const float x = cycle(hashed(index, 1) + time * speed / screen.x) * screen.x;
        const float y = hashed(index, 2) * screen.y;
        const float twinkle = 0.55F + 0.45F * std::sin(time * (1.0F + hashed(index, 3) * 3.0F) +
                                                       hashed(index, 4) * tau);
        const float size = 0.6F + static_cast<float>(layer) * 0.5F + hashed(index, 5) * 0.8F;
        drawDot({x, y}, size, fade(WHITE, (0.25F + 0.3F * layer) * twinkle));
        if (hashed(index, 6) > 0.93F) {
            drawStar({x, y}, 4, size * 6.0F * twinkle, size * 0.5F, 0.0F, fade(WHITE, 0.7F));
        }
    }
}

static void drawFarIsland(Vector2 center, float width, float time, int seed) {
    const float bob = std::sin(time * 0.5F + static_cast<float>(seed)) * 5.0F;
    const IslandShape shape{{center.x, center.y + bob}, width, width * 0.26F, width * 0.8F, seed};
    const Color rock = {20, 16, 40, 255};
    drawIslandBody(shape, rock, fade(titleViolet, 0.6F), time);
    drawIslandTop(shape, {18, 16, 38, 255}, fade(titleViolet, 0.55F));
}

static void drawFarIslands(float time) {
    drawFarIsland({250.0F, 330.0F}, 120.0F, time, 11);
    drawFarIsland({1385.0F, 235.0F}, 92.0F, time, 17);
    drawFarIsland({1290.0F, 610.0F}, 58.0F, time, 23);
    const float bob = std::sin(time * 0.5F + 17.0F) * 5.0F;
    const Vector2 portal{1385.0F, 222.0F + bob};
    drawGlow(portal, 120.0F, fade({190, 110, 255, 255}, 0.25F));
    Structure gate;
    gate.energy = portalCharge;
    gate.dir = Dir::North;
    drawScaledAt(portal, 1.5F, [&gate, time] { drawPortal(gate, {0, 0}, time); });
    const float glowBob = std::sin(time * 0.5F + 11.0F) * 5.0F;
    drawGlow({250.0F, 318.0F + glowBob}, 60.0F, fade(titleCyan, 0.3F));
    DrawCircleV({250.0F, 318.0F + glowBob}, 3.0F, mix(titleCyan, WHITE, 0.5F));
}

static void drawLurkers(float time) {
    const auto hover = [time](float x, float y, float phase) {
        return Vector2{x + std::sin(time * 0.4F + phase) * 14.0F,
                       y + std::sin(time * 0.7F + phase) * 10.0F};
    };
    drawShadow(CreatureKind::Brute, hover(1500.0F, 470.0F, 1.0F), 40.0F, 1.0F, time);
    drawShadow(CreatureKind::Shade, hover(110.0F, 640.0F, 2.0F), 28.0F, 2.0F, time);
    drawShadow(CreatureKind::Shade, hover(300.0F, 800.0F, 3.5F), 18.0F, 3.5F, time);
    drawShadow(CreatureKind::Wisp, hover(1250.0F, 130.0F, 4.0F), 16.0F, 4.0F, time);
    drawShadow(CreatureKind::Wisp, hover(95.0F, 230.0F, 5.0F), 13.0F, 5.0F, time);
}

static Color moteColor(int index) {
    const float pick = hashed(index, 13);
    if (pick < 0.5F) {
        return titleCyan;
    }
    return pick < 0.8F ? Color{180, 140, 255, 255} : titleGold;
}

static void drawMotes(float time) {
    for (int i = 0; i < 80; ++i) {
        const float rise = cycle(hashed(i, 11) + time * (0.015F + hashed(i, 12) * 0.03F));
        const float x = 200.0F + hashed(i, 10) * 1200.0F + std::sin(time * 0.6F + i) * 18.0F;
        const float y = 900.0F - rise * 900.0F;
        const float alpha = std::sin(rise * tau / 2.0F);
        const float size = 1.2F + hashed(i, 14) * 1.8F;
        DrawPoly({x, y}, 10, size * 3.0F, 0.0F, fade(moteColor(i), 0.12F * alpha));
        drawDot({x, y}, size, fade(mix(moteColor(i), WHITE, 0.4F), alpha));
    }
}

static void drawBokeh(float time) {
    for (int i = 0; i < 7; ++i) {
        const float x = cycle(hashed(i, 31) + time * 0.006F) * 1800.0F - 100.0F;
        const float y = hashed(i, 32) * 900.0F + std::sin(time * 0.3F + i) * 20.0F;
        DrawCircleV({x, y}, 18.0F + hashed(i, 33) * 26.0F, fade(moteColor(i + 3), 0.035F));
    }
}

static void drawMenuShade(Vector2 screen) {
    const int width = static_cast<int>(screen.x);
    const int height = static_cast<int>(screen.y);
    const int band = height * 2 / 5;
    DrawRectangleGradientV(0, height - band, width, band, fade(BLACK, 0.0F), fade(BLACK, 0.85F));
}

void drawTitleScene(const TitleArt& art, Vector2 screen, float time) {
    const auto width = static_cast<float>(art.sky.texture.width);
    const auto height = static_cast<float>(art.sky.texture.height);
    DrawTexturePro(art.sky.texture, {0, 0, width, -height}, {0, 0, screen.x, screen.y}, {0, 0}, 0,
                   WHITE);
    for (int layer = 0; layer < 3; ++layer) {
        drawStarLayer(screen, time, layer);
    }
    BeginMode2D(titleCamera(screen));
    drawBokeh(time);
    drawFarIslands(time);
    drawMainIsland(time);
    drawLurkers(time);
    drawMotes(time);
    drawSigil({800.0F, 100.0F}, 56.0F, time);
    EndMode2D();
    drawMenuShade(screen);
}

} // namespace ley
