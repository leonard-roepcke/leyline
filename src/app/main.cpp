#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <string>

#include "app/actions.hpp"
#include "app/app.hpp"
#include "audio/sound.hpp"
#include "render/bloom.hpp"
#include "render/hud.hpp"
#include "render/layout.hpp"
#include "render/particles.hpp"
#include "render/scene.hpp"

namespace ley {

struct Options {
    std::string snapshot;
    int ticks = 300;
    std::uint64_t seed = 0;
    bool forge = false;
    bool demo = false;
    int frames = 1;
    bool hidden = false;
    float zoom = 1.0F;
    int ghost = -1;
};

static Options parseOptions(int argc, char** argv) {
    Options options;
    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        const bool hasValue = i + 1 < argc;
        if (arg == "--snapshot" && hasValue) {
            options.snapshot = argv[++i];
        } else if (arg == "--ticks" && hasValue) {
            options.ticks = static_cast<int>(std::strtol(argv[++i], nullptr, 10));
        } else if (arg == "--seed" && hasValue) {
            options.seed = std::strtoull(argv[++i], nullptr, 10);
        } else if (arg == "--frames" && hasValue) {
            options.frames = std::max(1, static_cast<int>(std::strtol(argv[++i], nullptr, 10)));
        } else if (arg == "--zoom" && hasValue) {
            options.zoom = std::strtof(argv[++i], nullptr);
        } else if (arg == "--ghost" && hasValue) {
            options.ghost = static_cast<int>(std::strtol(argv[++i], nullptr, 10));
        } else if (arg == "--hidden") {
            options.hidden = true;
        } else if (arg == "--forge") {
            options.forge = true;
        } else if (arg == "--demo") {
            options.demo = true;
        }
    }
    return options;
}

static TerrainCache warmAround(TerrainCache cache, const World& world) {
    const Tile center = tileAt(world.player);
    return warmTerrain(std::move(cache), world, {center.col - 64, center.row - 48},
                       {center.col + 64, center.row + 48});
}

static void renderScene(const World& world, const TerrainCache& cache, const Ui& ui,
                        const Bloom& bloom, Vector2 screen, float time,
                        const std::optional<Ghost>& ghost, const Particles& particles) {
    BeginTextureMode(bloom.scene);
    drawScene(world, cache, cameraFor(world, ui, screen), screen, time, ghost, particles);
    EndTextureMode();
    prepareBloom(bloom);
}

static void composite(const World& world, const TerrainCache& cache, const Ui& ui,
                      const Bloom& bloom, Vector2 screen, float time) {
    ClearBackground(BLACK);
    presentBloom(bloom);
    drawHud(world, cache, ui, screen, time);
    if (ui.forge) {
        drawForge(world, ui, screen, time);
    }
}

static std::optional<Ghost> snapshotGhost(const World& world, const Ui& ui) {
    if (!ui.slot || *ui.slot < 0 || *ui.slot >= hotbarSlots) {
        return std::nullopt;
    }
    const HotItem item = hotItem(*ui.slot);
    const Tile origin = tileAt(world.player);
    const Placement placement{{origin.col - 4, origin.row - 1}, item.kind, ui.dir, item.slot};
    return Ghost{placement, canPlace(world, placement)};
}

static int runSnapshot(const Options& options) {
    SetConfigFlags(FLAG_WINDOW_HIDDEN);
    InitWindow(1600, 900, "Leyline");
    const Vector2 screen{1600, 900};
    World world = options.demo ? demoWorld(options.seed) : newWorld(options.seed);
    Particles particles;
    for (int i = 0; i < options.ticks; ++i) {
        world = step(std::move(world), Input{});
        particles = updateParticles(spawnParticles(std::move(particles), world.events), 1.0F / 60);
    }
    Ui ui;
    ui.forge = options.forge;
    ui.forgeSlot = 1;
    ui.zoom = options.zoom;
    ui.slot = options.ghost >= 0 ? std::optional<int>{options.ghost} : std::nullopt;
    const std::optional<Ghost> ghost = snapshotGhost(world, ui);
    const Bloom bloom = loadBloom(1600, 900);
    RenderTexture2D output = LoadRenderTexture(1600, 900);
    const float time = static_cast<float>(options.ticks) / 60.0F;
    const TerrainCache cache = warmAround(TerrainCache{}, world);
    const double start = GetTime();
    for (int frame = 0; frame < options.frames; ++frame) {
        renderScene(world, cache, ui, bloom, screen, time, ghost, particles);
        BeginTextureMode(output);
        composite(world, cache, ui, bloom, screen, time);
        EndTextureMode();
    }
    TraceLog(LOG_INFO, "LEYLINE: %.2f ms per frame",
             (GetTime() - start) * 1000.0 / static_cast<double>(options.frames));
    Image image = LoadImageFromTexture(output.texture);
    ImageFlipVertical(&image);
    ImageFormat(&image, PIXELFORMAT_UNCOMPRESSED_R8G8B8);
    const bool saved = ExportImage(image, options.snapshot.c_str());
    UnloadImage(image);
    UnloadRenderTexture(output);
    unloadBloom(bloom);
    CloseWindow();
    return saved ? 0 : 1;
}

struct Game {
    World world;
    Ui ui;
    Drag drag;
    Input pending;
    Particles particles;
    TerrainCache terrain;
    double accumulator = 0;
    double sinceSave = 0;
};

static Game advance(Game game, Vector2 screen, double dt) {
    game.ui = handleKeys(game.ui, game.world);
    const Camera2D camera = cameraFor(game.world, game.ui, screen);
    Controls controls = gatherInput(game.world, game.ui, game.drag, camera, screen);
    game.ui = controls.ui;
    game.drag = controls.drag;
    game.pending = mergeInput(std::move(game.pending), std::move(controls.input));
    game.pending.respawn = playerDead(game.world) && game.world.deadTicks > 3 * ticksPerSecond;
    game.accumulator = std::min(game.accumulator + dt, 0.1);
    const double tickLength = 1.0 / ticksPerSecond;
    while (game.accumulator >= tickLength) {
        game.world = step(std::move(game.world), game.pending);
        game.particles = spawnParticles(std::move(game.particles), game.world.events);
        game.pending = withoutActions(std::move(game.pending));
        game.accumulator -= tickLength;
    }
    game.particles = updateParticles(std::move(game.particles), static_cast<float>(dt));
    return game;
}

static Game handleSaving(Game game, double dt) {
    game.sinceSave += dt;
    if (IsKeyPressed(KEY_F5) || game.sinceSave > 60.0) {
        saveWorld(game.world, savePath());
        game.sinceSave = 0;
    }
    if (IsKeyPressed(KEY_F9)) {
        game.world = loadWorld(savePath()).value_or(std::move(game.world));
        game.pending = withoutActions(std::move(game.pending));
    }
    return game;
}

static int runGame(const Options& options) {
    SetConfigFlags(static_cast<unsigned int>(FLAG_WINDOW_RESIZABLE) |
                   static_cast<unsigned int>(FLAG_MSAA_4X_HINT) |
                   static_cast<unsigned int>(FLAG_VSYNC_HINT) |
                   (options.hidden ? static_cast<unsigned int>(FLAG_WINDOW_HIDDEN) : 0U));
    InitWindow(1600, 900, "Leyline");
    SetExitKey(KEY_NULL);
    if (!options.hidden) {
        InitAudioDevice();
    }
    const std::uint64_t seed =
        options.seed != 0 ? options.seed : static_cast<std::uint64_t>(std::time(nullptr));
    Game game;
    game.world = loadWorld(savePath()).value_or(newWorld(seed));
    Bloom bloom = loadBloom(GetScreenWidth(), GetScreenHeight());
    SoundBank sounds = loadSounds();
    const int frameLimit = options.hidden ? options.frames : -1;
    for (int frame = 0; !WindowShouldClose() && frame != frameLimit; ++frame) {
        const Vector2 screen{static_cast<float>(GetScreenWidth()),
                             static_cast<float>(GetScreenHeight())};
        bloom = resizeBloom(bloom, GetScreenWidth(), GetScreenHeight());
        const double dt = GetFrameTime();
        game = advance(std::move(game), screen, dt);
        game = handleSaving(std::move(game), dt);
        sounds = playEvents(sounds, game.world);
        const Camera2D camera = cameraFor(game.world, game.ui, screen);
        const auto time = static_cast<float>(GetTime());
        game.terrain = warmAround(std::move(game.terrain), game.world);
        renderScene(game.world, game.terrain, game.ui, bloom, screen, time,
                    ghostAt(game.world, game.ui, camera, screen), game.particles);
        BeginDrawing();
        composite(game.world, game.terrain, game.ui, bloom, screen, time);
        EndDrawing();
    }
    saveWorld(game.world, savePath());
    unloadSounds(sounds);
    unloadBloom(bloom);
    if (IsAudioDeviceReady()) {
        CloseAudioDevice();
    }
    CloseWindow();
    return 0;
}

} // namespace ley

int main(int argc, char** argv) {
    const ley::Options options = ley::parseOptions(argc, argv);
    return options.snapshot.empty() ? ley::runGame(options) : ley::runSnapshot(options);
}
