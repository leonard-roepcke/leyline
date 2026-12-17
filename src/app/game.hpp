#pragma once

#include <cstdint>
#include <optional>
#include <string>

#include <raylib.h>

#include "app/app.hpp"
#include "app/flow.hpp"
#include "render/bloom.hpp"
#include "render/fx.hpp"
#include "render/particles.hpp"
#include "render/terrain_cache.hpp"
#include "render/title.hpp"

namespace ley {

struct Options {
    std::string snapshot;
    int ticks = 300;
    std::uint64_t seed = 0;
    bool demo = false;
    int frames = 1;
    bool hidden = false;
    float zoom = 1.0F;
    int ghost = -1;
    bool title = false;
    bool dead = false;
    int deadTicks = 150;
    std::optional<float> hp;
    bool gameOver = false;
    int hoverSlot = -1;
    std::optional<Difficulty> difficulty;
    MenuItem hover = MenuItem::None;
    int speed = 1;
};

Options parseOptions(int argc, char** argv);

struct Game {
    World world;
    Ui ui;
    Drag drag;
    Input pending;
    Particles particles;
    Flourishes fx;
    Counter essence;
    TerrainCache terrain;
    double accumulator = 0;
    double sinceSave = 0;
    Clock clock;
    float hurt = 0;
    float nova = 10;
    float overAge = 0;
};

struct Session {
    Screen screen = Screen::Title;
    Game game;
    std::optional<Difficulty> saved;
    MenuItem focus = MenuItem::Normal;
    float fade = 1;
    bool quit = false;
};

Game startGame(World world);
Game advanceGame(Game game, Vector2 screen, double dt);
Game handleSaving(Game game, double dt);
Game settleGame(Game game, double dt);
bool leavesGame(const Game& game);
std::optional<Ghost> liveGhost(const Game& game, Vector2 screen);
void renderGame(const Game& game, const Bloom& bloom, Vector2 screen, float time,
                const std::optional<Ghost>& ghost);
void composeGame(const Game& game, const Bloom& bloom, Vector2 screen, float time, Vector2 mouse);

std::optional<Difficulty> savedDifficulty();
Session openTitle(Session session);
Session updateTitle(Session session, Vector2 screen);
Session beginWorld(Session session, Difficulty difficulty);
Session updateGameOver(Session session, Vector2 screen, double dt);
void renderTitle(const Session& session, const Bloom& bloom, const TitleArt& art, Vector2 screen,
                 float time, MenuItem hover);

int runSnapshot(const Options& options);

} // namespace ley
