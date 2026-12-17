#include <doctest/doctest.h>

#include <algorithm>

#include "app/actions.hpp"
#include "app/flow.hpp"
#include "io/save.hpp"
#include "render/menu.hpp"

using namespace ley;

static World deadWorld(int deadTicks) {
    World world = newWorld(3);
    world.playerHp = 0.0F;
    world.deadTicks = deadTicks;
    return world;
}

TEST_CASE("menu shows continue only with a save") {
    const auto withSave = menuButtons(1600, 900, true);
    const auto withoutSave = menuButtons(1600, 900, false);
    CHECK(withSave.size() == withoutSave.size() + 1);
    CHECK(withSave.front().item == MenuItem::Continue);
    CHECK(std::ranges::none_of(
        withoutSave, [](const MenuButton& button) { return button.item == MenuItem::Continue; }));
}

TEST_CASE("menu hit-testing finds each button at its center and nothing in empty space") {
    for (const float width : {1600.0F, 1280.0F, 2560.0F}) {
        const auto buttons = menuButtons(width, 900, true);
        for (const MenuButton& button : buttons) {
            CHECK(menuHit(buttons, button.x, button.y) == button.item);
            CHECK(menuHit(buttons, button.x + button.radius * 0.9F, button.y) == button.item);
        }
        CHECK(menuHit(buttons, 5.0F, 5.0F) == MenuItem::None);
    }
}

TEST_CASE("menu buttons do not overlap") {
    const auto buttons = menuButtons(1600, 900, true);
    for (std::size_t i = 0; i < buttons.size(); ++i) {
        for (std::size_t other = i + 1; other < buttons.size(); ++other) {
            const float dx = buttons[i].x - buttons[other].x;
            const float dy = buttons[i].y - buttons[other].y;
            const float reach = buttons[i].radius + buttons[other].radius;
            CHECK(dx * dx + dy * dy > reach * reach);
        }
    }
}

TEST_CASE("difficulty items round-trip") {
    for (const Difficulty difficulty : {Difficulty::Easy, Difficulty::Normal, Difficulty::Hard}) {
        CHECK(newGameDifficulty(difficultyItem(difficulty)) == difficulty);
    }
    CHECK_FALSE(newGameDifficulty(MenuItem::Continue));
    CHECK_FALSE(newGameDifficulty(MenuItem::Quit));
}

TEST_CASE("focus steps through the menu and clamps at the ends") {
    CHECK(defaultFocus(true) == MenuItem::Continue);
    CHECK(defaultFocus(false) == MenuItem::Normal);
    CHECK(stepFocus(MenuItem::Normal, 1, false) == MenuItem::Hard);
    CHECK(stepFocus(MenuItem::Hard, 1, false) == MenuItem::Hard);
    CHECK(stepFocus(MenuItem::Easy, -1, false) == MenuItem::Easy);
    CHECK(stepFocus(MenuItem::Easy, -1, true) == MenuItem::Continue);
    CHECK(stepFocus(MenuItem::Continue, 1, false) == MenuItem::Normal);
}

TEST_CASE("screen transitions") {
    CHECK(screenAfter(Screen::Title, MenuItem::None, false) == Screen::Title);
    CHECK(screenAfter(Screen::Title, MenuItem::Quit, false) == Screen::Title);
    CHECK(screenAfter(Screen::Title, MenuItem::Continue, false) == Screen::Playing);
    CHECK(screenAfter(Screen::Title, MenuItem::Hard, false) == Screen::Playing);
    CHECK(screenAfter(Screen::Playing, MenuItem::None, false) == Screen::Playing);
    CHECK(screenAfter(Screen::Playing, MenuItem::None, true) == Screen::Title);
}

TEST_CASE("escape empties the hand before leaving the game") {
    CHECK_FALSE(escapeLeavesGame(true, false));
    CHECK(escapeLeavesGame(false, false));
    CHECK(escapeLeavesGame(true, true));
}

TEST_CASE("digit keys pick the first ten slots and shift digits the next six") {
    CHECK(slotKey(0) == KeyCap{1, false, true});
    CHECK(slotKey(8) == KeyCap{9, false, true});
    CHECK(slotKey(9) == KeyCap{0, false, true});
    CHECK(slotKey(10) == KeyCap{1, true, true});
    CHECK(slotKey(15) == KeyCap{6, true, true});
    CHECK_FALSE(slotKey(16).bound);
    CHECK_FALSE(slotKey(-1).bound);
    for (int i = 0; i < digitKeys + shiftedSlots; ++i) {
        const KeyCap key = slotKey(i);
        CHECK(slotForKey(key.digit, key.shift) == i);
    }
    CHECK_FALSE(slotForKey(7, true).has_value());
    CHECK_FALSE(slotForKey(0, true).has_value());
    CHECK_FALSE(slotForKey(10, false).has_value());
}

TEST_CASE("respawn becomes available after the delay") {
    CHECK(respawnCharge(0) == doctest::Approx(0.0F));
    CHECK(respawnCharge(respawnDelay / 2) == doctest::Approx(0.5F));
    CHECK(respawnCharge(respawnDelay * 3) == doctest::Approx(1.0F));
    CHECK_FALSE(respawnReady(deadWorld(respawnDelay - 1)));
    CHECK(respawnReady(deadWorld(respawnDelay)));
    CHECK_FALSE(respawnReady(newWorld(3)));
}

TEST_CASE("respawn request is ignored early and survives input merging") {
    CHECK_FALSE(requestRespawn(Input{}, deadWorld(10), true).respawn);
    CHECK_FALSE(requestRespawn(Input{}, deadWorld(respawnDelay), false).respawn);
    const Input requested = requestRespawn(Input{}, deadWorld(respawnDelay), true);
    CHECK(requested.respawn);
    CHECK(mergeInput(requested, Input{}).respawn);
    CHECK(mergeInput(Input{}, requested).respawn);
    CHECK_FALSE(withoutActions(requested).respawn);
}

TEST_CASE("merged respawn input revives the mage at a tick boundary") {
    World world = deadWorld(respawnDelay);
    Input pending = requestRespawn(Input{}, world, true);
    pending = mergeInput(std::move(pending), Input{});
    world = step(std::move(world), pending);
    CHECK_FALSE(playerDead(world));
    CHECK(world.playerHp == doctest::Approx(playerMaxHp));
}

TEST_CASE("hurt flash rises on damage and decays otherwise") {
    const float hit = hurtFlash(0.0F, 100.0F, 90.0F, 0.016F);
    CHECK(hit > 0.0F);
    CHECK(hurtFlash(hit, 90.0F, 90.0F, 0.1F) < hit);
    CHECK(hurtFlash(0.0F, 90.0F, 95.0F, 0.1F) == doctest::Approx(0.0F));
    CHECK(dangerLevel(playerMaxHp, 0.0F, 1.0F) == doctest::Approx(0.0F));
    CHECK(dangerLevel(10.0F, 0.0F, 1.0F) > 0.0F);
}

TEST_CASE("respawn button sits below the fallen mage and is hit at its center") {
    const MenuButton button = respawnButton(1600, 900);
    CHECK(button.y > 450.0F);
    CHECK(buttonHit(button, button.x, button.y));
    CHECK_FALSE(buttonHit(button, 800.0F, 450.0F));
}

TEST_CASE("tick plan runs one step per tick at normal speed and none while paused") {
    const double tick = 1.0 / ticksPerSecond;
    const TickPlan normal = planTicks(0.0, tick, Clock{});
    CHECK(normal.steps == 1);
    CHECK(normal.accumulator == doctest::Approx(0.0));
    CHECK(planTicks(0.0, tick, Clock{true, 4}).steps == 0);
    CHECK(planTicks(0.5 * tick, 0.0, Clock{true, 1}).accumulator == doctest::Approx(0.5 * tick));
}

TEST_CASE("tick plan scales with speed and never exceeds the per-frame cap") {
    const double tick = 1.0 / ticksPerSecond;
    CHECK(planTicks(0.0, tick, Clock{false, 2}).steps == 2);
    CHECK(planTicks(0.0, tick, Clock{false, 4}).steps == 4);
    const TickPlan stalled = planTicks(0.0, 1.0, Clock{false, 4});
    CHECK(stalled.steps == maxStepsPerFrame);
    CHECK(stalled.accumulator < tick);
    const TickPlan partial = planTicks(0.0, 0.5 * tick, Clock{});
    CHECK(partial.steps == 0);
    CHECK(planTicks(partial.accumulator, 0.5 * tick, Clock{}).steps == 1);
}

TEST_CASE("clock controls") {
    CHECK(togglePause(Clock{}).paused);
    CHECK_FALSE(togglePause(togglePause(Clock{})).paused);
    CHECK(faster(Clock{}).speed == 2);
    CHECK(faster(Clock{false, 4}).speed == 4);
    CHECK(slower(Clock{false, 4}).speed == 2);
    CHECK(slower(Clock{}).speed == 1);
    CHECK(quickSpeed(Clock{}).speed == 4);
    CHECK(quickSpeed(Clock{false, 2}).speed == 1);
    CHECK(cycleClock(Clock{}) == Clock{false, 2});
    CHECK(cycleClock(Clock{false, 4}) == Clock{true, 1});
    CHECK(cycleClock(Clock{true, 4}) == Clock{false, 1});
}

TEST_CASE("clock button is clickable and separate from the respawn button") {
    const MenuButton clock = clockButton(1600, 900);
    CHECK(buttonHit(clock, clock.x, clock.y));
    const MenuButton respawn = respawnButton(1600, 900);
    CHECK_FALSE(buttonHit(clock, respawn.x, respawn.y));
}

static World shatteredWorld() {
    World world = newWorld(8, Difficulty::Hard);
    world.heartShards = 0;
    return world;
}

TEST_CASE("a lost world switches to the game over screen") {
    CHECK(screenFor(Screen::Playing, newWorld(8)) == Screen::Playing);
    CHECK(screenFor(Screen::Playing, shatteredWorld()) == Screen::GameOver);
    CHECK(screenFor(Screen::Title, shatteredWorld()) == Screen::Title);
    CHECK(screenFor(Screen::GameOver, shatteredWorld()) == Screen::GameOver);
}

TEST_CASE("the game over screen leads home or into a new world") {
    CHECK(screenAfter(Screen::GameOver, MenuItem::None, false) == Screen::GameOver);
    CHECK(screenAfter(Screen::GameOver, MenuItem::Home, false) == Screen::Title);
    CHECK(screenAfter(Screen::GameOver, MenuItem::None, true) == Screen::Title);
    CHECK(screenAfter(Screen::GameOver, MenuItem::Retry, false) == Screen::Playing);
    CHECK_FALSE(gameOverChoosable(0.5F));
    CHECK(gameOverChoosable(2.0F));
}

TEST_CASE("a lost world is not kept and cannot be continued") {
    CHECK(keepsSave(newWorld(8)));
    CHECK_FALSE(keepsSave(shatteredWorld()));
    CHECK(continueDifficulty(newWorld(8, Difficulty::Easy)) == Difficulty::Easy);
    CHECK_FALSE(continueDifficulty(shatteredWorld()).has_value());
    CHECK_FALSE(continueDifficulty(std::nullopt).has_value());
    const std::optional<World> loaded = deserialize(serialize(shatteredWorld()));
    REQUIRE(loaded.has_value());
    CHECK_FALSE(continueDifficulty(loaded).has_value());
}

TEST_CASE("game over buttons are separate and hit at their centers") {
    const auto buttons = gameOverButtons(1600, 900);
    REQUIRE(buttons.size() == 2);
    CHECK(menuHit(buttons, buttons[0].x, buttons[0].y) == MenuItem::Home);
    CHECK(menuHit(buttons, buttons[1].x, buttons[1].y) == MenuItem::Retry);
    CHECK(menuHit(buttons, 800.0F, 450.0F) == MenuItem::None);
}

TEST_CASE("saves from older versions are treated as no save") {
    std::vector<std::uint8_t> bytes = serialize(newWorld(5, Difficulty::Hard));
    bytes[3] = '1';
    CHECK_FALSE(deserialize(bytes).has_value());
}

TEST_CASE("a save of a dead mage loads straight into the respawn screen") {
    const std::optional<World> loaded = deserialize(serialize(deadWorld(respawnDelay + 5)));
    REQUIRE(loaded.has_value());
    CHECK(playerDead(*loaded));
    CHECK(respawnReady(*loaded));
    CHECK(escapeLeavesGame(true, playerDead(*loaded)));
}
