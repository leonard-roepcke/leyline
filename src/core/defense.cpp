#include <algorithm>
#include <cmath>
#include <limits>

#include "core/random.hpp"
#include "core/systems.hpp"

namespace ley {

struct TowerStats {
    float range;
    float damage;
    int cooldown;
    int slow;
    int chain;
};

static TowerStats towerStats(Element element) {
    constexpr TowerStats table[] = {
        {4.0F, 1.0F, 30, 0, 0},   {5.0F, 2.0F, 24, 0, 0}, {5.0F, 1.0F, 24, 90, 0},
        {3.5F, 3.0F, 40, 0, 0},   {8.0F, 1.2F, 20, 0, 0}, {6.0F, 2.0F, 18, 60, 0},
        {4.5F, 4.5F, 36, 0, 0},   {7.0F, 2.0F, 20, 0, 3}, {5.0F, 1.5F, 30, 0, 0},
        {6.0F, 1.5F, 24, 180, 0}, {9.0F, 3.0F, 30, 0, 0},
    };
    return table[static_cast<int>(element)];
}

static std::optional<std::size_t> nearestCreature(const World& world, Vec pos, float range,
                                                  const std::vector<bool>& skip) {
    std::optional<std::size_t> best;
    float bestDist = range;
    for (std::size_t i = 0; i < world.creatures.size(); ++i) {
        const float dist = distance(pos, world.creatures[i].pos);
        if (!skip[i] && world.creatures[i].hp > 0.0F && dist <= bestDist) {
            bestDist = dist;
            best = i;
        }
    }
    return best;
}

static World fireTower(World world, Tile tile) {
    Structure& tower = world.structures.at(tile);
    const Orb ammo = tower.inputs.front();
    const TowerStats stats = towerStats(ammo.element);
    std::vector<bool> hit(world.creatures.size(), false);
    Vec from = tileCenter(tile);
    std::optional<std::size_t> target = nearestCreature(world, from, stats.range, hit);
    if (!target) {
        return world;
    }
    tower.inputs.erase(tower.inputs.begin());
    tower.timer = stats.cooldown;
    tower.tint = ammo.element;
    for (int jump = 0; jump <= stats.chain && target; ++jump) {
        Creature& creature = world.creatures[*target];
        creature.hp -= static_cast<float>(ammo.power) * stats.damage;
        creature.slowTicks = std::max(creature.slowTicks, stats.slow);
        hit[*target] = true;
        world.beams.push_back({from, creature.pos, ammo.element, 12});
        from = creature.pos;
        target = nearestCreature(world, from, 3.5F, hit);
    }
    world.events.push_back({EventKind::Shot, tileCenter(tile), ammo.element});
    return world;
}

World runTowers(World world) {
    std::vector<Tile> ready;
    for (auto& [tile, structure] : world.structures) {
        if (structure.kind != Kind::Tower) {
            continue;
        }
        if (structure.timer > 0) {
            structure.timer -= 1;
        } else if (!structure.inputs.empty()) {
            ready.push_back(tile);
        }
    }
    for (const Tile tile : ready) {
        world = fireTower(std::move(world), tile);
    }
    std::erase_if(world.creatures, [&world](const Creature& creature) {
        if (creature.hp > 0.0F) {
            return false;
        }
        world.events.push_back({EventKind::Killed, creature.pos, Element::Raw});
        return true;
    });
    return world;
}

static Vec spawnPoint(const World& world, int index) {
    const auto anchorIndex = static_cast<std::ptrdiff_t>(hashOf(world.seed, world.tick, index, 11) %
                                                         world.structures.size());
    const Tile anchor = std::next(world.structures.begin(), anchorIndex)->first;
    const float angle = unitHash(world.seed, world.tick, index, 12) * 6.2831853F;
    const float reach = 14.0F + unitHash(world.seed, world.tick, index, 13) * 8.0F;
    const Vec center = tileCenter(anchor);
    return {center.px + std::cos(angle) * reach, center.py + std::sin(angle) * reach};
}

World runDarkness(World world) {
    const bool pulse = world.tick >= firstPulse && (world.tick - firstPulse) % pulsePeriod == 0;
    if (!pulse || world.structures.empty()) {
        return world;
    }
    world.wave += 1;
    const int count = std::min(2 + world.wave * 2, 40);
    const float hp = 8.0F + static_cast<float>(world.wave) * 4.0F;
    for (int i = 0; i < count; ++i) {
        world.creatures.push_back({spawnPoint(world, i), hp, hp, 0});
    }
    world.events.push_back({EventKind::Pulse, world.player, Element::Raw});
    return world;
}

static std::optional<Tile> creatureTarget(const World& world, Vec pos) {
    std::optional<Tile> best;
    float bestScore = std::numeric_limits<float>::max();
    for (const auto& [tile, structure] : world.structures) {
        const float weight = structure.kind == Kind::Beacon ? 0.7F : 1.0F;
        const float score = distance(pos, tileCenter(tile)) * weight;
        if (score < bestScore) {
            bestScore = score;
            best = tile;
        }
    }
    return best;
}

static float creatureSpeed(const World& world, const Creature& creature) {
    float speed = 0.03F;
    if (creature.slowTicks > 0) {
        speed *= 0.4F;
    }
    if (!walkable(world, tileAt(creature.pos))) {
        speed *= 0.6F;
    }
    return speed;
}

World moveCreatures(World world) {
    std::vector<Tile> destroyed;
    const std::vector<LightSource> sources = lightSources(world);
    for (Creature& creature : world.creatures) {
        creature.hp -= 0.01F * lightFrom(sources, creature.pos);
        const std::optional<Tile> target = creatureTarget(world, creature.pos);
        if (!target) {
            continue;
        }
        const Vec goal = tileCenter(*target);
        if (distance(creature.pos, goal) > 0.8F) {
            creature.pos = moveToward(creature.pos, goal, creatureSpeed(world, creature));
            creature.slowTicks = std::max(0, creature.slowTicks - 1);
            continue;
        }
        Structure& victim = world.structures.at(*target);
        victim.hp -= 0.25F * (1.0F + static_cast<float>(world.wave) * 0.05F);
        victim.energy *= victim.kind == Kind::Beacon ? 0.995F : 1.0F;
        if (victim.hp <= 0.0F) {
            destroyed.push_back(*target);
        }
    }
    for (const Tile tile : destroyed) {
        world = removeStructure(std::move(world), tile, EventKind::Destroyed);
    }
    std::erase_if(world.creatures, [&world](const Creature& creature) {
        if (creature.hp > 0.0F) {
            return false;
        }
        world.events.push_back({EventKind::Killed, creature.pos, Element::Raw});
        return true;
    });
    return world;
}

World ageBeams(World world) {
    for (Beam& beam : world.beams) {
        beam.ttl -= 1;
    }
    std::erase_if(world.beams, [](const Beam& beam) { return beam.ttl <= 0; });
    return world;
}

} // namespace ley
