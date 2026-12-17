#include "app/flow.hpp"

#include <algorithm>
#include <cmath>

namespace ley {

Screen screenAfter(Screen current, MenuItem activated, bool leaveGame) {
    if (current == Screen::Playing) {
        return leaveGame ? Screen::Title : Screen::Playing;
    }
    if (current == Screen::GameOver) {
        if (activated == MenuItem::Retry) {
            return Screen::Playing;
        }
        return leaveGame || activated == MenuItem::Home ? Screen::Title : Screen::GameOver;
    }
    const bool starts = activated == MenuItem::Continue || newGameDifficulty(activated);
    return starts ? Screen::Playing : Screen::Title;
}

Screen screenFor(Screen current, const World& world) {
    return current == Screen::Playing && gameOver(world) ? Screen::GameOver : current;
}

bool keepsSave(const World& world) {
    return !gameOver(world);
}

std::optional<Difficulty> continueDifficulty(const std::optional<World>& saved) {
    if (!saved || !keepsSave(*saved)) {
        return std::nullopt;
    }
    return saved->difficulty;
}

bool gameOverChoosable(float age) {
    return age >= 1.6F;
}

bool escapeLeavesGame(bool handHeld, bool dead) {
    return dead || !handHeld;
}

Clock togglePause(Clock clock) {
    clock.paused = !clock.paused;
    return clock;
}

Clock faster(Clock clock) {
    clock.speed = std::min(4, clock.speed * 2);
    return clock;
}

Clock slower(Clock clock) {
    clock.speed = std::max(1, clock.speed / 2);
    return clock;
}

Clock quickSpeed(Clock clock) {
    clock.speed = clock.speed == 1 ? 4 : 1;
    return clock;
}

Clock cycleClock(Clock clock) {
    if (clock.paused) {
        return {false, 1};
    }
    return clock.speed >= 4 ? Clock{true, 1} : faster(clock);
}

TickPlan planTicks(double accumulator, double dt, const Clock& clock) {
    if (clock.paused) {
        return {0, accumulator};
    }
    const double tickLength = 1.0 / ticksPerSecond;
    const double limit = tickLength * maxStepsPerFrame;
    const double filled = std::min(accumulator + dt * clock.speed, limit);
    const int steps = std::min(maxStepsPerFrame, static_cast<int>(filled / tickLength + 1e-9));
    return {steps, std::max(0.0, filled - steps * tickLength)};
}

float respawnCharge(int deadTicks) {
    return std::clamp(static_cast<float>(deadTicks) / static_cast<float>(respawnDelay), 0.0F, 1.0F);
}

bool respawnReady(const World& world) {
    return playerDead(world) && world.deadTicks >= respawnDelay;
}

Input requestRespawn(Input pending, const World& world, bool requested) {
    pending.respawn = pending.respawn || (requested && respawnReady(world));
    return pending;
}

float hurtFlash(float flash, float previousHp, float hp, float dt) {
    if (hp < previousHp - 0.01F) {
        return std::min(1.0F, flash + 0.5F);
    }
    return std::max(0.0F, flash - dt * 1.6F);
}

float dangerLevel(float hp, float flash, float time) {
    const float low = std::clamp((0.4F - hp / playerMaxHp) / 0.4F, 0.0F, 1.0F);
    const float beat = 0.5F + 0.5F * std::sin(time * (4.0F + low * 4.0F));
    return std::clamp(std::max(flash * 0.8F, low * (0.25F + 0.45F * beat)), 0.0F, 1.0F);
}

} // namespace ley
