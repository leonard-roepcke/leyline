#pragma once

#include <optional>
#include <vector>

#include <raylib.h>

#include "core/world.hpp"
#include "render/menu.hpp"

namespace ley {

struct TitleArt {
    RenderTexture2D sky{};
};

TitleArt loadTitleArt(int width, int height);
TitleArt resizeTitleArt(TitleArt art, int width, int height);
void unloadTitleArt(const TitleArt& art);
void drawTitleScene(const TitleArt& art, Vector2 screen, float time);
void drawTitleMenu(const std::vector<MenuButton>& buttons, MenuItem highlight,
                   std::optional<Difficulty> saved, float time);
void drawDifficultyIcon(Difficulty difficulty, Vector2 center, float radius, float time);

} // namespace ley
