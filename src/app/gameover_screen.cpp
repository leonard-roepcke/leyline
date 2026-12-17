#include "app/game.hpp"

namespace ley {

static MenuItem gameOverChoice(float age, Vector2 screen) {
    if (!gameOverChoosable(age)) {
        return MenuItem::None;
    }
    if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER)) {
        return MenuItem::Retry;
    }
    if (!IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        return MenuItem::None;
    }
    const Vector2 mouse = GetMousePosition();
    return menuHit(gameOverButtons(screen.x, screen.y), mouse.x, mouse.y);
}

Game settleGame(Game game, double dt) {
    const auto seconds = static_cast<float>(dt);
    game.overAge += seconds;
    game.world = step(std::move(game.world), Input{});
    game.particles = updateParticles(std::move(game.particles), seconds);
    game.fx = ageFlourishes(std::move(game.fx), seconds);
    game.essence = followCounter(game.essence, game.world.essence, seconds);
    return game;
}

Session updateGameOver(Session session, Vector2 screen, double dt) {
    session.game = settleGame(std::move(session.game), dt);
    const MenuItem choice = gameOverChoice(session.game.overAge, screen);
    const Screen next = screenAfter(Screen::GameOver, choice, IsKeyPressed(KEY_ESCAPE));
    if (next == Screen::Title) {
        return openTitle(std::move(session));
    }
    if (next == Screen::Playing) {
        const Difficulty difficulty = session.game.world.difficulty;
        return beginWorld(std::move(session), difficulty);
    }
    return session;
}

} // namespace ley
