#include <array>
#include <cmath>

#include "render/palette.hpp"
#include "render/shapes.hpp"
#include "render/structures.hpp"
#include "render/title_parts.hpp"

namespace ley {

static constexpr Color groundColor{24, 21, 50, 255};
static constexpr Color rockColor{52, 36, 98, 255};

using Route = std::array<Vector2, 5>;

static constexpr std::array<Route, 3> routes{{
    {{{-1.02F, 0.22F}, {-0.72F, 0.32F}, {-0.40F, 0.16F}, {-0.05F, 0.02F}, {0.38F, -0.12F}}},
    {{{-0.40F, 0.16F}, {-0.32F, -0.30F}, {0.02F, -0.66F}, {0.30F, -0.76F}, {0.55F, -0.80F}}},
    {{{-0.40F, 0.16F}, {-0.22F, 0.56F}, {0.12F, 0.58F}, {0.52F, 0.58F}, {0.97F, 0.26F}}},
}};

static Vector2 routePoint(const IslandShape& shape, const Route& route, float fraction) {
    const float scaled = fraction * static_cast<float>(route.size() - 1);
    const auto index = std::min(route.size() - 2, static_cast<std::size_t>(scaled));
    const float local = scaled - static_cast<float>(index);
    const Vector2 from = onSurface(shape, route[index].x, route[index].y);
    const Vector2 to = onSurface(shape, route[index + 1].x, route[index + 1].y);
    return {from.x + (to.x - from.x) * local, from.y + (to.y - from.y) * local};
}

static void drawRoute(const IslandShape& shape, const Route& route, float time, int salt) {
    constexpr int steps = 24;
    for (int i = 0; i < steps; ++i) {
        const float from = static_cast<float>(i) / steps;
        const float to = static_cast<float>(i + 1) / steps;
        const float pulse = 0.5F + 0.5F * std::sin(from * 14.0F - time * 3.0F + salt);
        const Vector2 start = routePoint(shape, route, from);
        const Vector2 end = routePoint(shape, route, to);
        DrawLineEx(start, end, 9.0F, fade(titleCyan, 0.08F + 0.06F * pulse));
        DrawLineEx(start, end, 2.6F, fade(titleCyan, 0.55F + 0.4F * pulse));
    }
    for (int i = 0; i < 3; ++i) {
        const float phase = cycle(time * 0.12F + static_cast<float>(i) / 3.0F + salt * 0.21F);
        const Element element = (i + salt) % 3 == 0 ? Element::Fire : Element::Raw;
        drawOrb(Orb{element, 4}, routePoint(shape, route, phase), 1.5F);
    }
}

static void drawFall(Vector2 lip, float time, int salt) {
    constexpr int steps = 12;
    for (int i = 0; i < steps; ++i) {
        const float fraction = static_cast<float>(i) / steps;
        const float sway = std::sin(time * 1.1F + fraction * 3.0F + salt) * fraction * 10.0F;
        const Vector2 from{lip.x + sway, lip.y + fraction * 190.0F};
        const Vector2 to{lip.x + sway, lip.y + (fraction + 1.0F / steps) * 190.0F};
        DrawLineEx(from, to, 5.0F * (1.0F - fraction) + 1.0F,
                   fade(titleCyan, 0.55F * (1.0F - fraction)));
    }
    for (int i = 0; i < 4; ++i) {
        const float phase = cycle(time * 0.35F + static_cast<float>(i) / 4.0F + salt * 0.3F);
        const float sway = std::sin(time * 1.1F + phase * 3.0F + salt) * phase * 10.0F;
        drawDot({lip.x + sway, lip.y + phase * 190.0F}, 2.2F,
                fade(mix(titleCyan, WHITE, 0.5F), 1.0F - phase));
    }
}

static void drawGodRays(Vector2 center, float time) {
    constexpr int rays = 11;
    for (int i = 0; i < rays; ++i) {
        const float angle = static_cast<float>(i) * tau / rays + time * 0.03F;
        const float length = 520.0F + 260.0F * hashed(i, 41);
        const float width = 40.0F + 50.0F * hashed(i, 42);
        const float breath = 0.6F + 0.4F * std::sin(time * 0.7F + static_cast<float>(i) * 1.9F);
        drawSpike(center, angle, length, width, fade(titleGold, 0.035F * breath));
    }
}

static void drawSunburst(Vector2 center, float time) {
    const float breath = 1.0F + 0.08F * std::sin(time * 1.8F);
    drawGlow(center, 70.0F * breath, fade(titleGold, 0.55F));
    constexpr int rays = 16;
    for (int i = 0; i < rays; ++i) {
        const float angle = static_cast<float>(i) * tau / rays + time * 0.15F;
        const float length = (i % 2 == 0 ? 46.0F : 26.0F) * breath;
        drawSpike(polar(center, angle, 10.0F), angle, length, 7.0F, fade(titleGold, 0.9F));
    }
    DrawCircleV(center, 15.0F, titleGold);
    drawStar(center, 4, 16.0F, 5.0F, -time * 0.3F, mix(titleGold, WHITE, 0.7F));
    DrawCircleV(center, 5.0F, WHITE);
}

static void drawBeaconLandmark(Vector2 center, float time) {
    drawGodRays(center, time);
    const Vector2 lifted{center.x, center.y - 34.0F + std::sin(time * 1.2F) * 4.0F};
    DrawLineEx(center, lifted, 3.0F, fade(titleGold, 0.5F));
    DrawEllipse(static_cast<int>(center.x), static_cast<int>(center.y), 22.0F, 7.0F,
                fade(titleGold, 0.6F));
    drawSunburst(lifted, time);
}

static const World& towerWorld() {
    static const World world = [] {
        World built;
        Structure tower;
        tower.kind = Kind::Tower;
        tower.tint = Element::Fire;
        tower.inputs.assign(4, Orb{Element::Fire, 6});
        built.structures[{0, 0}] = tower;
        return built;
    }();
    return world;
}

static void drawLandmarks(const IslandShape& shape, float time) {
    const Vector2 well = onSurface(shape, -0.40F, 0.16F);
    drawGlow(well, 120.0F, fade(titleCyan, 0.14F));
    Structure spring;
    spring.timer = static_cast<int>(cycle(time * 0.4F) * wellPeriod);
    const WellTone springTone{titleCyan, titleCyan, static_cast<float>(wellPeriod)};
    drawScaledAt(well, 2.1F,
                 [&spring, time, &springTone] { drawWellAt(spring, {0, 0}, time, springTone); });
    const Vector2 glyph = onSurface(shape, 0.02F, -0.66F);
    const Recipe recipe{Rune::Fire, Rune::Amplify, Rune::Split};
    drawScaledAt(glyph, 1.9F, [&recipe, time] {
        drawGlow({0, 0}, 30.0F, fade(elementColor(Element::Fire), 0.35F));
        DrawCircleV({0, 0}, 14.5F, {16, 15, 34, 255});
        drawRuneCircle(recipe, {0, 0}, 11.0F, time * 0.6F, elementColor(Element::Fire));
    });
    const Vector2 tower = onSurface(shape, -0.78F, -0.06F);
    drawScaledAt(tower, 1.9F, [time] {
        rlTranslatef(-tilePx / 2.0F, -tilePx / 2.0F, 0.0F);
        drawTower(towerWorld(), {0, 0}, towerWorld().structures.at({0, 0}), time);
    });
    Structure grower;
    grower.energy = 12.0F;
    grower.dir = Dir::North;
    drawScaledAt(onSurface(shape, 0.12F, 0.58F), 1.7F,
                 [&grower, time] { drawGrower(grower, {0, 0}, time); });
}

static void drawMageFigure(Vector2 feet, float time) {
    const float bob = std::sin(time * 1.6F) * 2.0F;
    const float flutter = std::sin(time * 2.3F) * 3.0F;
    DrawEllipse(static_cast<int>(feet.x), static_cast<int>(feet.y), 16.0F, 5.0F, fade(BLACK, 0.5F));
    drawGlow({feet.x, feet.y - 26.0F}, 90.0F, fade(WHITE, 0.1F));
    const Vector2 neck{feet.x, feet.y - 34.0F + bob};
    drawTriangleAny(neck, {feet.x - 14.0F - flutter, feet.y}, {feet.x + 11.0F, feet.y},
                    {232, 230, 255, 255});
    drawTriangleAny(neck, {feet.x - 14.0F - flutter, feet.y},
                    {feet.x - 22.0F - flutter, feet.y - 6}, {170, 160, 230, 255});
    DrawCircleV({neck.x, neck.y - 6.0F}, 7.5F, WHITE);
    drawTriangleAny({neck.x - 7.0F, neck.y - 8.0F}, {neck.x + 7.0F, neck.y - 8.0F},
                    {neck.x - 2.0F, neck.y - 22.0F}, {232, 230, 255, 255});
    const Vector2 staffTop{feet.x + 17.0F, feet.y - 52.0F + bob};
    DrawLineEx({feet.x + 13.0F, feet.y + 2.0F}, staffTop, 2.5F, {200, 190, 240, 255});
    drawGlow(staffTop, 34.0F, fade(titleCyan, 0.55F + 0.2F * std::sin(time * 3.0F)));
    DrawCircleV(staffTop, 4.5F, mix(titleCyan, WHITE, 0.6F));
    drawStar(staffTop, 4, 11.0F, 2.0F, time * 0.8F, fade(WHITE, 0.8F));
}

static void drawTileDots(const IslandShape& shape) {
    constexpr int columns = 26;
    constexpr int rows = 8;
    for (int row = 0; row < rows; ++row) {
        for (int col = 0; col < columns; ++col) {
            const float across = -1.0F + (static_cast<float>(col) + 0.5F) * 2.0F / columns;
            const float along = -1.0F + (static_cast<float>(row) + 0.5F) * 2.0F / rows;
            const float reach = across * across + along * along;
            if (reach < 0.82F) {
                drawDot(onSurface(shape, across, along), 1.3F,
                        fade(titleViolet, 0.35F * (1.0F - reach)));
            }
        }
    }
}

static void drawCrystals(const IslandShape& shape, float time) {
    constexpr int crystals = 9;
    for (int i = 0; i < crystals; ++i) {
        const float across = -0.7F + 1.4F * hashed(i, 51);
        const float drop =
            shape.depth * (0.15F + 0.45F * hashed(i, 52)) * (1.0F - std::abs(across));
        const Vector2 tip{shape.center.x + across * shape.radiusX * 0.8F,
                          shape.center.y + shape.radiusY + drop};
        const Color color = i % 3 == 0 ? titleCyan : Color{180, 140, 255, 255};
        const float glint = 0.5F + 0.5F * std::sin(time * 1.7F + static_cast<float>(i) * 2.3F);
        drawGlow(tip, 26.0F, fade(color, 0.25F * glint));
        drawKite(tip, tau / 4.0F, 12.0F + 8.0F * hashed(i, 53), 5.0F, 7.0F,
                 fade(mix(color, WHITE, 0.2F), 0.5F + 0.5F * glint));
    }
}

IslandShape mainIslandShape(float time) {
    return {{800.0F, 438.0F + std::sin(time * 0.6F) * 6.0F}, 400.0F, 112.0F, 225.0F, 3};
}

Vector2 titleBeaconSpot(const IslandShape& shape) {
    return onSurface(shape, 0.38F, -0.12F);
}

void drawMainIsland(float time) {
    const IslandShape shape = mainIslandShape(time);
    const Vector2 center = shape.center;
    drawIslandBody(shape, rockColor, titleViolet, time);
    drawFall(onSurface(shape, -1.0F, 0.24F), time, 1);
    drawFall(onSurface(shape, 0.95F, 0.3F), time, 2);
    drawCrystals(shape, time);
    drawIslandTop(shape, groundColor, titleViolet);
    drawGlow(center, 300.0F, fade(titleViolet, 0.1F));
    drawTileDots(shape);
    const Vector2 beacon = titleBeaconSpot(shape);
    DrawEllipse(static_cast<int>(beacon.x), static_cast<int>(beacon.y), 230.0F, 70.0F,
                fade(titleGold, 0.12F));
    for (std::size_t i = 0; i < routes.size(); ++i) {
        drawRoute(shape, routes[i], time, static_cast<int>(i));
    }
    drawLandmarks(shape, time);
    drawBeaconLandmark(beacon, time);
    drawScaledAt(onSurface(shape, -0.14F, 0.3F), 1.3F, [time] { drawMageFigure({0, 0}, time); });
}

} // namespace ley
