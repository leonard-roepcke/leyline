#include <algorithm>
#include <cmath>

#include "core/systems.hpp"

namespace ley {

static constexpr float playerSpeed = 0.09F;
static constexpr float respawnBurst = 10.0F;

static Vec movePlayer(const World& world, Vec move) {
    const float length = std::hypot(move.px, move.py);
    if (length == 0.0F) {
        return world.player;
    }
    const float stepX = move.px / length * playerSpeed;
    const float stepY = move.py / length * playerSpeed;
    Vec pos = world.player;
    if (walkable(world, tileAt({pos.px + stepX, pos.py}))) {
        pos.px += stepX;
    }
    if (walkable(world, tileAt({pos.px, pos.py + stepY}))) {
        pos.py += stepY;
    }
    return pos;
}

World removeStructure(World world, Tile tile, EventKind kind) {
    if (world.structures.erase(tile) == 0) {
        return world;
    }
    std::erase_if(world.orbs, [tile](const MovingOrb& moving) { return moving.tile == tile; });
    world.events.push_back({kind, tileCenter(tile), Element::Raw});
    return world;
}

static World placeStructure(World world, const Placement& placement) {
    if (!canPlace(world, placement)) {
        return world;
    }
    Structure structure;
    structure.kind = placement.kind;
    structure.dir = placement.dir;
    structure.slot = placement.slot;
    structure.hp = structureMaxHp(placement.kind);
    structure.tint = placement.kind == Kind::Infuser ? placement.element : Element::Raw;
    const auto existing = world.structures.find(placement.tile);
    if (existing != world.structures.end() &&
        (existing->second.dir == placement.dir || existing->second.kind == Kind::Path)) {
        return world;
    }
    world.essence -= placementCost(world, placement);
    world.structures.insert_or_assign(placement.tile, structure);
    world.events.push_back({EventKind::Placed, tileCenter(placement.tile), Element::Raw});
    return world;
}

static World editRecipe(World world, const RecipeEdit& edit) {
    const bool inRange =
        edit.slot >= 0 && edit.slot < glyphSlots && edit.cell >= 0 && edit.cell < recipeCells;
    const bool allowed =
        edit.rune == Rune::None || world.knowledge.runes[static_cast<int>(edit.rune)];
    if (inRange && allowed) {
        world.recipes[static_cast<std::size_t>(edit.slot)][static_cast<std::size_t>(edit.cell)] =
            edit.rune;
    }
    return world;
}

static Vec respawnPoint(const World& world) {
    std::optional<Vec> best;
    float bestDist = 0.0F;
    for (const auto& [tile, structure] : world.structures) {
        const float dist = distance(world.player, tileCenter(tile));
        const bool haven = structure.kind == Kind::Beacon || structure.kind == Kind::Heart;
        if (haven && (!best || dist < bestDist)) {
            best = tileCenter(tile);
            bestDist = dist;
        }
    }
    return best.value_or(spawnPosition(world.seed));
}

static World respawnPlayer(World world) {
    world.player = respawnPoint(world);
    world.playerHp = playerMaxHp;
    world.deadTicks = 0;
    std::erase_if(world.creatures, [&world](const Creature& creature) {
        if (distance(creature.pos, world.player) > respawnBurst) {
            return false;
        }
        world.events.push_back({EventKind::Killed, creature.pos, Element::Raw});
        return true;
    });
    world.events.push_back({EventKind::Respawned, world.player, Element::Raw});
    return world;
}

static World dismantle(World world, Tile tile) {
    const Structure* structure = structureAt(world, tile);
    if (structure == nullptr || structure->kind == Kind::Heart) {
        return world;
    }
    world.essence += refundOf(structure->kind);
    return removeStructure(std::move(world), tile, EventKind::Removed);
}

World applyInput(World world, const Input& input) {
    if (playerDead(world)) {
        return input.respawn ? respawnPlayer(std::move(world)) : world;
    }
    world.player = movePlayer(world, input.move);
    for (const Tile tile : input.removals) {
        world = dismantle(std::move(world), tile);
    }
    for (const Placement& placement : input.place) {
        world = placeStructure(std::move(world), placement);
    }
    for (const RecipeEdit& edit : input.edits) {
        world = editRecipe(std::move(world), edit);
    }
    return world;
}

Knowledge learn(Knowledge knowledge, Relic relic) {
    using enum Relic;
    const auto rune = [&knowledge](Rune value) { knowledge.runes[static_cast<int>(value)] = true; };
    const auto kind = [&knowledge](Kind value) { knowledge.kinds[static_cast<int>(value)] = true; };
    switch (relic) {
    case Water:
        rune(Rune::Water);
        break;
    case Earth:
        rune(Rune::Earth);
        break;
    case Air:
        rune(Rune::Air);
        break;
    case Amplify:
        rune(Rune::Amplify);
        break;
    case Merge:
        rune(Rune::Merge);
        break;
    case Filter:
        rune(Rune::Filter);
        break;
    case Delay:
        rune(Rune::Delay);
        break;
    case Invert:
        rune(Rune::Invert);
        break;
    case Grower:
        kind(Kind::Grower);
        break;
    case Portal:
        kind(Kind::Portal);
        break;
    case None:
        break;
    }
    return knowledge;
}

World updatePlayer(World world) {
    if (playerDead(world)) {
        world.deadTicks += 1;
        return world;
    }
    const bool threatened =
        std::ranges::any_of(world.creatures, [&world](const Creature& creature) {
            return distance(creature.pos, world.player) < 8.0F;
        });
    if (!threatened) {
        world.playerHp = std::min(playerMaxHp, world.playerHp + 0.08F);
    }
    return world;
}

World discoverRelics(World world) {
    if (playerDead(world)) {
        return world;
    }
    const Tile center = tileAt(world.player);
    for (int dRow = -1; dRow <= 1; ++dRow) {
        for (int dCol = -1; dCol <= 1; ++dCol) {
            const Tile tile{center.col + dCol, center.row + dRow};
            const Relic relic = relicAt(world, tile);
            if (relic == Relic::None) {
                continue;
            }
            world.takenRelics.insert(tile);
            world.knowledge = learn(world.knowledge, relic);
            world.events.push_back({EventKind::Discovered, tileCenter(tile), Element::Raw});
        }
    }
    return world;
}

static World frozen(World world) {
    world = ageBeams(std::move(world));
    world.tick += 1;
    return world;
}

World step(World world, const Input& input) {
    world.events.clear();
    if (gameOver(world)) {
        return frozen(std::move(world));
    }
    world = applyInput(std::move(world), input);
    world = discoverRelics(std::move(world));
    world = runWells(std::move(world));
    world = moveOrbs(std::move(world));
    world = runGlyphs(std::move(world));
    world = runProcessors(std::move(world));
    world = runConsumers(std::move(world));
    world = runMints(std::move(world));
    world = runLabs(std::move(world));
    world = runHeart(std::move(world));
    world = runTowers(std::move(world));
    world = runDarkness(std::move(world));
    world = moveCreatures(std::move(world));
    world = runRegeneration(std::move(world));
    world = ageBeams(std::move(world));
    world = updatePlayer(std::move(world));
    world.tick += 1;
    return world;
}

} // namespace ley
