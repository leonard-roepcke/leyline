#include <random>

#include "app/game.hpp"
#include "render/title.hpp"

namespace ley {

std::optional<Difficulty> savedDifficulty() {
    return continueDifficulty(loadWorld(savePath()));
}

Session openTitle(Session session) {
    session.screen = Screen::Title;
    session.saved = savedDifficulty();
    session.focus = defaultFocus(session.saved.has_value());
    session.fade = 1.0F;
    return session;
}

static std::uint64_t freshSeed() {
    std::random_device device;
    return (static_cast<std::uint64_t>(device()) << 32U) ^ device();
}

Session beginWorld(Session session, Difficulty difficulty) {
    World world = newWorld(freshSeed(), difficulty);
    saveWorld(world, savePath());
    session.screen = Screen::Playing;
    session.game = startGame(std::move(world));
    session.fade = 1.0F;
    return session;
}

static Session activate(Session session, MenuItem item) {
    session.quit = item == MenuItem::Quit;
    std::optional<World> world;
    if (item == MenuItem::Continue) {
        world = loadWorld(savePath());
        world = continueDifficulty(world) ? world : std::nullopt;
        session.saved = world ? session.saved : std::nullopt;
    }
    if (const std::optional<Difficulty> difficulty = newGameDifficulty(item)) {
        return beginWorld(std::move(session), *difficulty);
    }
    if (!world) {
        session.focus = defaultFocus(session.saved.has_value());
        return session;
    }
    session.screen = screenAfter(Screen::Title, item, false);
    session.game = startGame(std::move(*world));
    session.fade = 1.0F;
    return session;
}

static MenuItem keyFocus(MenuItem focus, bool hasSave) {
    constexpr MenuItem digits[] = {MenuItem::Easy, MenuItem::Normal, MenuItem::Hard};
    for (int i = 0; i < 3; ++i) {
        if (IsKeyPressed(KEY_ONE + i) || IsKeyPressed(KEY_KP_1 + i)) {
            focus = digits[i];
        }
    }
    if (IsKeyPressed(KEY_LEFT) || IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_A)) {
        focus = stepFocus(focus, -1, hasSave);
    }
    if (IsKeyPressed(KEY_RIGHT) || IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_D)) {
        focus = stepFocus(focus, 1, hasSave);
    }
    return focus;
}

static bool confirmPressed() {
    return IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER);
}

Session updateTitle(Session session, Vector2 screen) {
    const bool hasSave = session.saved.has_value();
    const auto buttons = menuButtons(screen.x, screen.y, hasSave);
    const Vector2 mouse = GetMousePosition();
    const MenuItem hovered = menuHit(buttons, mouse.x, mouse.y);
    const Vector2 delta = GetMouseDelta();
    if (hovered != MenuItem::None && hovered != MenuItem::Quit && (delta.x != 0 || delta.y != 0)) {
        session.focus = hovered;
    }
    session.focus = keyFocus(session.focus, hasSave);
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && hovered != MenuItem::None) {
        return activate(std::move(session), hovered);
    }
    const MenuItem focus = session.focus;
    return confirmPressed() ? activate(std::move(session), focus) : session;
}

void renderTitle(const Session& session, const Bloom& bloom, const TitleArt& art, Vector2 screen,
                 float time, MenuItem hover) {
    const auto buttons = menuButtons(screen.x, screen.y, session.saved.has_value());
    BeginTextureMode(bloom.scene);
    drawTitleScene(art, screen, time);
    drawTitleMenu(buttons, hover == MenuItem::None ? session.focus : hover, session.saved, time);
    EndTextureMode();
    prepareBloom(bloom);
}

} // namespace ley
