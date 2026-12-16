#include <cmath>

#include "render/hud.hpp"
#include "render/layout.hpp"
#include "render/palette.hpp"

namespace ley {

static constexpr Color cellFill{21, 21, 42, 255};
static constexpr Color cellLine{50, 50, 84, 255};
static constexpr Color highlight{180, 220, 255, 255};

static Vector2 middle(Rectangle rect) {
    return {rect.x + rect.width / 2.0F, rect.y + rect.height / 2.0F};
}

static void drawCellBox(Rectangle rect, bool active) {
    DrawRectangleRounded(rect, 0.2F, 6, cellFill);
    DrawRectangleRoundedLinesEx(rect, 0.2F, 6, active ? 2.5F : 1.5F, active ? highlight : cellLine);
}

static void drawTabs(const World& world, const Ui& ui, Vector2 screen) {
    for (int slot = 0; slot < glyphSlots; ++slot) {
        const Rectangle rect = forgeTab(slot, screen);
        drawCellBox(rect, slot == ui.forgeSlot);
        const std::vector<Orb> outputs =
            previewRecipe(world.recipes[static_cast<std::size_t>(slot)]);
        const Color tint = outputs.empty() ? cellLine : elementColor(outputs.front().element);
        drawKindIcon(Kind::Glyph, middle(rect), 14.0F, tint);
    }
}

static void drawGrid(const World& world, const Ui& ui, Vector2 screen, float time) {
    const Recipe& recipe = world.recipes[static_cast<std::size_t>(ui.forgeSlot)];
    for (int cell = 0; cell < recipeCells; ++cell) {
        const Rectangle rect = forgeCell(cell, screen);
        const Rune rune = recipe[static_cast<std::size_t>(cell)];
        drawCellBox(rect, false);
        if (rune == Rune::None) {
            DrawCircleV(middle(rect), 2.0F, cellLine);
            continue;
        }
        const Color color = runeColor(rune);
        drawGlow(middle(rect), 30.0F,
                 fade(color, 0.15F + 0.05F * std::sin(time * 3.0F + static_cast<float>(cell))));
        drawRune(rune, middle(rect), 18.0F, color);
    }
    for (int cell = 0; cell + 1 < recipeCells; ++cell) {
        if (cell % 3 == 2) {
            continue;
        }
        const Rectangle rect = forgeCell(cell, screen);
        drawArrow({rect.x + rect.width + 4.0F, rect.y + rect.height / 2.0F}, Dir::East, 3.0F,
                  cellLine);
    }
}

static void drawPalette(const World& world, Vector2 screen) {
    for (int i = 0; i < paletteSize; ++i) {
        const Rectangle rect = forgePalette(i, screen);
        const Rune rune = paletteRune(i);
        const bool known = world.knowledge.runes[static_cast<int>(rune)];
        const bool hovered = CheckCollisionPointRec(GetMousePosition(), rect);
        drawCellBox(rect, hovered && known);
        if (known) {
            drawRune(rune, middle(rect), 16.0F, runeColor(rune));
        } else {
            drawLock(middle(rect), 8.0F, cellLine);
        }
    }
}

static void drawPreview(const World& world, const Ui& ui, Vector2 screen, float time) {
    const Rectangle area = forgePreview(screen);
    drawCellBox(area, false);
    const Recipe& recipe = world.recipes[static_cast<std::size_t>(ui.forgeSlot)];
    const int arity = recipeArity(recipe);
    const std::vector<Orb> outputs = previewRecipe(recipe);
    const Vector2 center = middle(area);
    const float phase = std::fmod(time, 2.4F) / 2.4F;
    drawKindIcon(Kind::Glyph, center, 18.0F,
                 outputs.empty() ? cellLine : elementColor(outputs.front().element));
    const float startX = area.x + 28.0F;
    const float endX = area.x + area.width - 28.0F;
    if (phase < 0.5F) {
        const float travel = phase / 0.5F;
        for (int i = 0; i < arity; ++i) {
            const float laneY =
                center.y + (static_cast<float>(i) - static_cast<float>(arity - 1) / 2.0F) * 34.0F;
            drawOrb({Element::Raw, 4},
                    {startX + (center.x - 24.0F - startX) * travel,
                     laneY + (center.y - laneY) * travel},
                    1.4F);
        }
        return;
    }
    const float travel = (phase - 0.5F) / 0.5F;
    const auto count = static_cast<float>(outputs.size());
    for (std::size_t i = 0; i < outputs.size(); ++i) {
        const float laneY = center.y + (static_cast<float>(i) - (count - 1) / 2.0F) * 26.0F;
        drawOrb(outputs[i],
                {center.x + 24.0F + (endX - center.x - 24.0F) * travel,
                 center.y + (laneY - center.y) * travel},
                1.4F);
    }
}

void drawForge(const World& world, const Ui& ui, Vector2 screen, float time) {
    DrawRectangleRec({0, 0, screen.x, screen.y}, {0, 0, 0, 120});
    const Rectangle panel = forgePanel(screen);
    DrawRectangleRounded(panel, 0.06F, 8, {11, 11, 22, 240});
    DrawRectangleRoundedLinesEx(panel, 0.06F, 8, 2.0F, {122, 92, 255, 160});
    drawTabs(world, ui, screen);
    drawGrid(world, ui, screen, time);
    drawPalette(world, screen);
    drawPreview(world, ui, screen, time);
}

} // namespace ley
