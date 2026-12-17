#include <algorithm>
#include <ctime>

#include "app/game.hpp"
#include "audio/sound.hpp"

namespace ley {

static Session stepSession(Session session, Vector2 screen, double dt) {
    session.fade = std::max(0.0F, session.fade - static_cast<float>(dt) * 2.5F);
    if (session.screen == Screen::Title) {
        return updateTitle(std::move(session), screen);
    }
    if (session.screen == Screen::GameOver) {
        return updateGameOver(std::move(session), screen, dt);
    }
    const bool leave = IsKeyPressed(KEY_ESCAPE) && leavesGame(session.game);
    if (screenAfter(session.screen, MenuItem::None, leave) == Screen::Title) {
        persistWorld(session.game.world, savePath());
        return openTitle(std::move(session));
    }
    session.game = advanceGame(std::move(session.game), screen, dt);
    session.game = handleSaving(std::move(session.game), dt);
    session.screen = screenFor(session.screen, session.game.world);
    if (session.screen == Screen::GameOver) {
        persistWorld(session.game.world, savePath());
    }
    return session;
}

static void drawFrame(const Session& session, const Bloom& bloom, const TitleArt& art,
                      Vector2 screen, float time) {
    const Vector2 mouse = GetMousePosition();
    if (session.screen == Screen::Title) {
        const auto buttons = menuButtons(screen.x, screen.y, session.saved.has_value());
        renderTitle(session, bloom, art, screen, time, menuHit(buttons, mouse.x, mouse.y));
    } else {
        renderGame(session.game, bloom, screen, time, liveGhost(session.game, screen));
    }
    BeginDrawing();
    if (session.screen == Screen::Title) {
        ClearBackground(BLACK);
        presentBloom(bloom, Grade{});
    } else {
        composeGame(session.game, bloom, screen, time, mouse);
    }
    DrawRectangle(0, 0, static_cast<int>(screen.x), static_cast<int>(screen.y),
                  ColorAlpha(BLACK, session.fade));
    EndDrawing();
}

static Session initialSession(const Options& options) {
    Session session = openTitle(Session{});
    if (!options.difficulty) {
        return session;
    }
    const std::uint64_t seed =
        options.seed != 0 ? options.seed : static_cast<std::uint64_t>(std::time(nullptr));
    session.game = startGame(newWorld(seed, *options.difficulty));
    session.screen = Screen::Playing;
    return session;
}

static void openWindow(const Options& options) {
    SetConfigFlags(static_cast<unsigned int>(FLAG_WINDOW_RESIZABLE) |
                   static_cast<unsigned int>(FLAG_MSAA_4X_HINT) |
                   static_cast<unsigned int>(FLAG_VSYNC_HINT) |
                   (options.hidden ? static_cast<unsigned int>(FLAG_WINDOW_HIDDEN) : 0U));
    InitWindow(1600, 900, "Leyline");
    SetExitKey(KEY_NULL);
    if (!options.hidden) {
        InitAudioDevice();
    }
}

static int runGame(const Options& options) {
    openWindow(options);
    Session session = initialSession(options);
    Bloom bloom = loadBloom(GetScreenWidth(), GetScreenHeight());
    TitleArt art = loadTitleArt(GetScreenWidth(), GetScreenHeight());
    SoundBank sounds = loadSounds();
    const World calm;
    const int frameLimit = options.hidden ? options.frames : -1;
    for (int frame = 0; !WindowShouldClose() && !session.quit && frame != frameLimit; ++frame) {
        const Vector2 screen{static_cast<float>(GetScreenWidth()),
                             static_cast<float>(GetScreenHeight())};
        bloom = resizeBloom(bloom, GetScreenWidth(), GetScreenHeight());
        art = resizeTitleArt(art, GetScreenWidth(), GetScreenHeight());
        session = stepSession(std::move(session), screen, GetFrameTime());
        const bool playing = session.screen != Screen::Title;
        sounds = playEvents(sounds, playing ? session.game.world : calm);
        drawFrame(session, bloom, art, screen, static_cast<float>(GetTime()));
    }
    if (session.screen != Screen::Title) {
        persistWorld(session.game.world, savePath());
    }
    unloadSounds(sounds);
    unloadTitleArt(art);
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
