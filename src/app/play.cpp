#include <algorithm>
#include <cmath>

#include "app/actions.hpp"
#include "app/game.hpp"
#include "render/economy_hud.hpp"
#include "render/gameover.hpp"
#include "render/heart.hpp"
#include "render/hud.hpp"
#include "render/menu.hpp"
#include "render/overlay.hpp"
#include "render/scene.hpp"

namespace ley {

static TerrainCache warmAround(TerrainCache cache, const World& world) {
    const Tile center = tileAt(world.player);
    return warmTerrain(std::move(cache), world, {center.col - 64, center.row - 48},
                       {center.col + 64, center.row + 48});
}

Game startGame(World world) {
    Game game;
    game.world = std::move(world);
    game.terrain = warmAround(TerrainCache{}, game.world);
    game.essence = startCounter(game.world.essence);
    return game;
}

bool leavesGame(const Game& game) {
    return escapeLeavesGame(game.ui.slot.has_value(), playerDead(game.world));
}

static bool respawnPressed(Vector2 screen) {
    const MenuButton button = respawnButton(screen.x, screen.y);
    const Vector2 mouse = GetMousePosition();
    const bool clicked =
        IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && buttonHit(button, mouse.x, mouse.y);
    return clicked || IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER);
}

static bool clockClicked(Vector2 screen) {
    const MenuButton button = clockButton(screen.x, screen.y);
    const Vector2 mouse = GetMousePosition();
    return IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && buttonHit(button, mouse.x, mouse.y);
}

static Clock clockKeys(Clock clock, Vector2 screen) {
    if (IsKeyPressed(KEY_SPACE)) {
        clock = togglePause(clock);
    }
    if (IsKeyPressed(KEY_EQUAL) || IsKeyPressed(KEY_KP_ADD)) {
        clock = faster(clock);
    }
    if (IsKeyPressed(KEY_MINUS) || IsKeyPressed(KEY_KP_SUBTRACT)) {
        clock = slower(clock);
    }
    if (IsKeyPressed(KEY_F)) {
        clock = quickSpeed(clock);
    }
    return clockClicked(screen) ? cycleClock(clock) : clock;
}

static Game gatherControls(Game game, Vector2 screen) {
    if (playerDead(game.world)) {
        game.drag = Drag{};
        game.pending = mergeInput(std::move(game.pending), Input{});
        game.pending = requestRespawn(std::move(game.pending), game.world, respawnPressed(screen));
        return game;
    }
    game.ui = handleKeys(game.ui, game.world);
    const Camera2D camera = cameraFor(game.world, game.ui, screen);
    Controls controls = gatherInput(game.world, game.ui, game.drag, camera, screen);
    game.ui = controls.ui;
    game.drag = controls.drag;
    game.pending = mergeInput(std::move(game.pending), std::move(controls.input));
    return game;
}

static bool respawned(const World& world) {
    return std::ranges::any_of(
        world.events, [](const Event& event) { return event.kind == EventKind::Respawned; });
}

static Game runTicks(Game game, double dt) {
    const TickPlan plan = planTicks(game.accumulator, dt, game.clock);
    game.accumulator = plan.accumulator;
    for (int i = 0; i < plan.steps; ++i) {
        game.world = step(std::move(game.world), game.pending);
        game.particles = spawnParticles(std::move(game.particles), game.world.events);
        game.fx = spawnFlourishes(std::move(game.fx), game.world.events);
        game.nova = respawned(game.world) ? 0.0F : game.nova;
        game.pending = withoutActions(std::move(game.pending));
    }
    return game;
}

Game advanceGame(Game game, Vector2 screen, double dt) {
    game.clock = clockKeys(game.clock, screen);
    game = gatherControls(std::move(game), screen);
    const float previousHp = game.world.playerHp;
    game.nova += static_cast<float>(dt);
    game = runTicks(std::move(game), dt);
    game.hurt = hurtFlash(game.hurt, previousHp, game.world.playerHp, static_cast<float>(dt));
    game.particles = updateParticles(std::move(game.particles), static_cast<float>(dt));
    game.fx = ageFlourishes(std::move(game.fx), static_cast<float>(dt));
    game.essence = followCounter(game.essence, game.world.essence, static_cast<float>(dt));
    game.terrain = warmAround(std::move(game.terrain), game.world);
    return game;
}

Game handleSaving(Game game, double dt) {
    game.sinceSave += dt;
    if (IsKeyPressed(KEY_F5) || game.sinceSave > 60.0) {
        persistWorld(game.world, savePath());
        game.sinceSave = 0;
    }
    if (IsKeyPressed(KEY_F9)) {
        game.world = loadWorld(savePath()).value_or(std::move(game.world));
        game.pending = withoutActions(std::move(game.pending));
    }
    return game;
}

std::optional<Ghost> liveGhost(const Game& game, Vector2 screen) {
    if (playerDead(game.world) || gameOver(game.world)) {
        return std::nullopt;
    }
    return ghostAt(game.world, game.ui, cameraFor(game.world, game.ui, screen), screen);
}

void renderGame(const Game& game, const Bloom& bloom, Vector2 screen, float time,
                const std::optional<Ghost>& ghost) {
    Camera2D camera = cameraFor(game.world, game.ui, screen);
    const float shake = shakeStrength(game.fx);
    camera.offset.x += shake * std::sin(time * 53.0F);
    camera.offset.y += shake * std::cos(time * 41.0F);
    BeginTextureMode(bloom.scene);
    drawScene(game.world, game.terrain, camera, screen, time, ghost, game.particles, game.fx);
    EndTextureMode();
    prepareBloom(bloom);
}

void composeGame(const Game& game, const Bloom& bloom, Vector2 screen, float time, Vector2 mouse) {
    ClearBackground(BLACK);
    if (gameOver(game.world)) {
        presentBloom(bloom, gameOverGrade(game.overAge));
        drawGameOver(game.world, screen, game.overAge, time, mouse);
        return;
    }
    const float danger = dangerLevel(game.world.playerHp, game.hurt, time);
    presentBloom(bloom, gameGrade(game.world, danger));
    drawNova({screen.x / 2.0F, screen.y / 2.0F}, game.nova, game.ui.zoom);
    if (playerDead(game.world)) {
        drawSoul({screen.x / 2.0F, screen.y / 2.0F}, game.world.deadTicks, time, game.ui.zoom);
        const MenuButton button = respawnButton(screen.x, screen.y);
        drawRespawn(game.world, screen, time, buttonHit(button, mouse.x, mouse.y));
        return;
    }
    drawHud(game.world, game.terrain, game.ui, screen, time, mouse);
    drawShardHud(game.world, screen, time);
    drawEssenceSparks(game.fx, cameraFor(game.world, game.ui, screen), screen);
    drawEssencePanel(game.world, game.essence, screen, time);
    drawHealthGem(game.world, screen, time);
    const MenuButton clock = clockButton(screen.x, screen.y);
    drawClock(clock, game.clock.paused, game.clock.speed, time, buttonHit(clock, mouse.x, mouse.y));
}

} // namespace ley
