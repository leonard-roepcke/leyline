#include <algorithm>

#include "app/game.hpp"
#include "render/layout.hpp"

namespace ley {

static constexpr int snapshotWidth = 1600;
static constexpr int snapshotHeight = 900;

static std::optional<Ghost> snapshotGhost(const World& world, const Ui& ui) {
    if (!ui.slot || *ui.slot < 0 || *ui.slot >= hotbarSlots) {
        return std::nullopt;
    }
    const HotItem item = hotItem(*ui.slot);
    const Tile origin = tileAt(world.player);
    const Placement placement{
        {origin.col - 4, origin.row - 1}, item.kind, ui.dir, item.slot, item.element};
    return Ghost{placement, canPlace(world, placement),
                 world.essence >= placementCost(world, placement)};
}

static Game endGame(Game game) {
    const std::optional<Tile> heart = heartTile(game.world);
    if (heart) {
        game.world.structures.erase(*heart);
    }
    game.world.heartShards = 0;
    game.world.wave = std::max(game.world.wave, 7);
    game.overAge = 4.0F;
    return game;
}

static Game snapshotGame(const Options& options) {
    const Difficulty difficulty = options.difficulty.value_or(Difficulty::Normal);
    World world = options.demo ? demoWorld(options.seed) : newWorld(options.seed, difficulty);
    Game game = startGame(std::move(world));
    for (int i = 0; i < options.ticks; ++i) {
        game.world = step(std::move(game.world), Input{});
        game.particles = updateParticles(
            spawnParticles(std::move(game.particles), game.world.events), 1.0F / 60);
        game.fx = ageFlourishes(spawnFlourishes(std::move(game.fx), game.world.events), 1.0F / 60);
        game.essence = followCounter(game.essence, game.world.essence, 1.0F / 60);
    }
    game.world.playerHp = options.dead ? 0.0F : options.hp.value_or(game.world.playerHp);
    game.world.deadTicks = options.dead ? options.deadTicks : game.world.deadTicks;
    game.hurt = options.hp ? 0.6F : 0.0F;
    game.clock = Clock{options.speed <= 0, std::max(1, options.speed)};
    game.ui.zoom = options.zoom;
    if (options.gameOver) {
        game = endGame(std::move(game));
    }
    game.ui.slot = options.ghost >= 0 ? std::optional<int>{options.ghost} : std::nullopt;
    return game;
}

static Session snapshotSession(const Options& options) {
    Session session;
    session.saved = options.difficulty.value_or(Difficulty::Hard);
    session.focus = MenuItem::None;
    return session;
}

static Vector2 snapshotMouse(const Options& options, Vector2 screen) {
    if (options.hoverSlot >= 0 && options.hoverSlot < hotbarSlots) {
        const Rectangle rect = hotbarRect(options.hoverSlot, screen);
        return {rect.x + rect.width / 2.0F, rect.y + rect.height / 2.0F};
    }
    if (options.gameOver) {
        const MenuButton retry = gameOverButtons(screen.x, screen.y).back();
        return {retry.x, retry.y};
    }
    const MenuButton respawn = respawnButton(screen.x, screen.y);
    return {respawn.x, respawn.y};
}

struct Targets {
    Bloom bloom;
    TitleArt art;
    RenderTexture2D output;
};

static void renderFrame(const Options& options, const Game& game, const Targets& targets,
                        float time) {
    const Bloom& bloom = targets.bloom;
    const Vector2 screen{snapshotWidth, snapshotHeight};
    if (options.title) {
        renderTitle(snapshotSession(options), bloom, targets.art, screen, time, options.hover);
    } else {
        renderGame(game, bloom, screen, time, snapshotGhost(game.world, game.ui));
    }
    BeginTextureMode(targets.output);
    if (options.title) {
        ClearBackground(BLACK);
        presentBloom(bloom, Grade{});
    } else {
        composeGame(game, bloom, screen, time, snapshotMouse(options, screen));
    }
    EndTextureMode();
}

static bool exportTexture(const RenderTexture2D& output, const std::string& path) {
    Image image = LoadImageFromTexture(output.texture);
    ImageFlipVertical(&image);
    ImageFormat(&image, PIXELFORMAT_UNCOMPRESSED_R8G8B8);
    const bool saved = ExportImage(image, path.c_str());
    UnloadImage(image);
    return saved;
}

int runSnapshot(const Options& options) {
    SetConfigFlags(FLAG_WINDOW_HIDDEN);
    InitWindow(snapshotWidth, snapshotHeight, "Leyline");
    const Game game = snapshotGame(options);
    const Targets targets{loadBloom(snapshotWidth, snapshotHeight),
                          loadTitleArt(snapshotWidth, snapshotHeight),
                          LoadRenderTexture(snapshotWidth, snapshotHeight)};
    const float time = static_cast<float>(options.ticks) / 60.0F;
    const double start = GetTime();
    for (int frame = 0; frame < options.frames; ++frame) {
        renderFrame(options, game, targets, time);
    }
    TraceLog(LOG_INFO, "LEYLINE: %.2f ms per frame",
             (GetTime() - start) * 1000.0 / static_cast<double>(options.frames));
    const bool saved = exportTexture(targets.output, options.snapshot);
    UnloadRenderTexture(targets.output);
    unloadTitleArt(targets.art);
    unloadBloom(targets.bloom);
    CloseWindow();
    return saved ? 0 : 1;
}

} // namespace ley
