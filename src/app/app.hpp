#pragma once

#include <filesystem>
#include <optional>

#include <raylib.h>

#include "core/world.hpp"
#include "render/hud.hpp"
#include "render/scene.hpp"

namespace ley {

struct Drag {
    std::optional<Tile> lastBuild;
    std::optional<Tile> lastRemove;
};

struct Controls {
    Input input;
    Ui ui;
    Drag drag;
};

Ui handleKeys(Ui ui, const World& world);
Controls gatherInput(const World& world, Ui ui, Drag drag, const Camera2D& camera, Vector2 screen);
std::optional<Ghost> ghostAt(const World& world, const Ui& ui, const Camera2D& camera,
                             Vector2 screen);
Camera2D cameraFor(const World& world, const Ui& ui, Vector2 screen);

std::filesystem::path savePath();
bool saveWorld(const World& world, const std::filesystem::path& path);
bool persistWorld(const World& world, const std::filesystem::path& path);
std::optional<World> loadWorld(const std::filesystem::path& path);

World demoWorld(std::uint64_t seed);

} // namespace ley
