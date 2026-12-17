#pragma once

#include <cstdint>
#include <optional>

#include "core/world.hpp"
#include "render/menu.hpp"

namespace ley {

enum class Screen : std::uint8_t { Title, Playing, GameOver };

inline constexpr int respawnDelay = 2 * ticksPerSecond;
inline constexpr int maxStepsPerFrame = 8;

struct Clock {
    bool paused = false;
    int speed = 1;
    bool operator==(const Clock&) const = default;
};

struct TickPlan {
    int steps = 0;
    double accumulator = 0;
};

Clock togglePause(Clock clock);
Clock faster(Clock clock);
Clock slower(Clock clock);
Clock quickSpeed(Clock clock);
Clock cycleClock(Clock clock);
TickPlan planTicks(double accumulator, double dt, const Clock& clock);

Screen screenAfter(Screen current, MenuItem activated, bool leaveGame);
Screen screenFor(Screen current, const World& world);
bool keepsSave(const World& world);
std::optional<Difficulty> continueDifficulty(const std::optional<World>& saved);
bool gameOverChoosable(float age);
bool escapeLeavesGame(bool handHeld, bool dead);
float respawnCharge(int deadTicks);
bool respawnReady(const World& world);
Input requestRespawn(Input pending, const World& world, bool requested);
float hurtFlash(float flash, float previousHp, float hp, float dt);
float dangerLevel(float hp, float flash, float time);

} // namespace ley
