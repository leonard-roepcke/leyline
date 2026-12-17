#include <algorithm>
#include <cmath>
#include <limits>

#include "core/random.hpp"
#include "core/systems.hpp"
#include "core/walls.hpp"

namespace ley {

TowerStats towerStats(Element element) {
    constexpr TowerStats table[] = {
        {6.0F, 1.0F, 30, 0, 0},   {7.5F, 2.0F, 24, 0, 0},  {7.5F, 1.0F, 24, 90, 0},
        {5.25F, 3.0F, 40, 0, 0},  {12.0F, 1.2F, 20, 0, 0}, {9.0F, 2.0F, 18, 60, 0},
        {6.75F, 4.5F, 36, 0, 0},  {10.5F, 2.0F, 20, 0, 3}, {7.5F, 1.5F, 30, 0, 0},
        {9.0F, 1.5F, 24, 180, 0}, {13.5F, 3.0F, 30, 0, 0},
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

static Structure chargeFromLeyline(Structure tower, std::optional<LeylineTier> tier) {
    if (!tier || static_cast<int>(tower.inputs.size()) >= inputCapacity(Kind::Tower)) {
        return tower;
    }
    tower.energy += 1.0F;
    if (tower.energy >= static_cast<float>(leylineAmmoPeriod)) {
        tower.energy = 0.0F;
        tower.inputs.push_back({Element::Raw, tierPower(*tier)});
    }
    return tower;
}

static World reapCreatures(World world) {
    std::erase_if(world.creatures, [&world](const Creature& creature) {
        if (creature.hp > 0.0F) {
            return false;
        }
        world.essence += killBounty(creature.kind, world.wave);
        world.events.push_back({EventKind::Killed, creature.pos, Element::Raw});
        return true;
    });
    return world;
}

World runTowers(World world) {
    std::vector<Tile> ready;
    for (auto& [tile, structure] : world.structures) {
        if (structure.kind != Kind::Tower) {
            continue;
        }
        structure = chargeFromLeyline(std::move(structure), leylineTier(world, tile));
        if (structure.timer > 0) {
            structure.timer -= 1;
        } else if (!structure.inputs.empty()) {
            ready.push_back(tile);
        }
    }
    for (const Tile tile : ready) {
        world = fireTower(std::move(world), tile);
    }
    return reapCreatures(std::move(world));
}

static Vec spawnCandidate(const World& world, int index, int attempt) {
    const int salt = index * 16 + attempt;
    const auto anchorIndex = static_cast<std::ptrdiff_t>(hashOf(world.seed, world.tick, salt, 11) %
                                                         world.structures.size());
    const Tile anchor = std::next(world.structures.begin(), anchorIndex)->first;
    const float angle = unitHash(world.seed, world.tick, salt, 12) * 6.2831853F;
    const float reach = 22.0F + unitHash(world.seed, world.tick, salt, 13) * 10.0F +
                        static_cast<float>(attempt) * 2.0F;
    const Vec center = tileCenter(anchor);
    return {center.px + std::cos(angle) * reach, center.py + std::sin(angle) * reach};
}

static Vec spawnPoint(const World& world, const std::vector<LightSource>& sources, int index) {
    Vec candidate = spawnCandidate(world, index, 0);
    for (int attempt = 1; attempt < 12 && lightFrom(sources, candidate) > 0.0F; ++attempt) {
        candidate = spawnCandidate(world, index, attempt);
    }
    return candidate;
}

struct KindStats {
    float hp;
    float speed;
    float damage;
};

static KindStats kindStats(CreatureKind kind) {
    switch (kind) {
    case CreatureKind::Brute:
        return {3.0F, 0.6F, 2.5F};
    case CreatureKind::Wisp:
        return {0.5F, 2.0F, 0.6F};
    default:
        return {1.0F, 1.0F, 1.0F};
    }
}

CreatureKind waveMember(int wave, int index, Difficulty difficulty) {
    const Rules rules = rulesFor(difficulty);
    if (wave >= rules.bruteWave && index % 5 == 0) {
        return CreatureKind::Brute;
    }
    if (wave >= rules.wispWave && index % 4 == 1) {
        return CreatureKind::Wisp;
    }
    return CreatureKind::Shade;
}

int waveSize(int wave, Difficulty difficulty) {
    const float base = (2.0F + 1.5F * static_cast<float>(wave)) * rulesFor(difficulty).countScale;
    return std::clamp(static_cast<int>(std::lround(base)), 1, 40);
}

float waveHp(int wave, Difficulty difficulty) {
    const auto level = static_cast<float>(wave);
    const Rules rules = rulesFor(difficulty);
    return (8.0F + 3.0F * level + 0.35F * rules.growth * level * level) * rules.hpScale;
}

World runDarkness(World world) {
    const int first = firstPulseOf(world);
    const bool pulse = world.tick >= first && (world.tick - first) % pulsePeriodOf(world) == 0;
    if (!pulse || world.structures.empty()) {
        return world;
    }
    world.wave += 1;
    const float hp = waveHp(world.wave, world.difficulty);
    const std::vector<LightSource> sources = lightSources(world);
    for (int i = 0; i < waveSize(world.wave, world.difficulty); ++i) {
        const CreatureKind kind = waveMember(world.wave, i, world.difficulty);
        const float scaled = hp * kindStats(kind).hp;
        world.creatures.push_back({spawnPoint(world, sources, i), scaled, scaled, 0, kind});
    }
    world.events.push_back({EventKind::Pulse, world.player, Element::Raw});
    return world;
}

struct Goal {
    Vec pos;
    std::optional<Tile> tile;
};

static float targetWeight(Kind kind) {
    switch (kind) {
    case Kind::Heart:
        return 0.4F;
    case Kind::Beacon:
    case Kind::Mint:
        return 0.7F;
    default:
        return 1.0F;
    }
}

static std::optional<Tile> creatureTarget(const World& world, Vec pos) {
    std::optional<Tile> best;
    float bestScore = std::numeric_limits<float>::max();
    for (const auto& [tile, structure] : world.structures) {
        if (structure.kind == Kind::Wall) {
            continue;
        }
        const float weight = targetWeight(structure.kind);
        const float score = distance(pos, tileCenter(tile)) * weight;
        if (score < bestScore) {
            bestScore = score;
            best = tile;
        }
    }
    return best;
}

static std::optional<Goal> creatureGoal(const World& world, Vec pos) {
    const std::optional<Tile> tile = creatureTarget(world, pos);
    const float playerDist = distance(pos, world.player);
    const bool huntPlayer = !playerDead(world) && playerDist < 7.0F &&
                            (!tile || playerDist < distance(pos, tileCenter(*tile)));
    if (huntPlayer) {
        return Goal{world.player, std::nullopt};
    }
    if (tile) {
        return Goal{tileCenter(*tile), tile};
    }
    return std::nullopt;
}

static float creatureSpeed(const World& world, const Creature& creature) {
    const float growth = 1.0F + std::min(0.4F, 0.03F * static_cast<float>(world.wave));
    float speed =
        0.03F * growth * kindStats(creature.kind).speed * rulesFor(world.difficulty).speedScale;
    if (creature.slowTicks > 0) {
        speed *= 0.4F;
    }
    if (!walkable(world, tileAt(creature.pos))) {
        speed *= 0.6F;
    }
    return speed;
}

static float creatureDamage(const World& world, const Creature& creature) {
    return (1.0F + static_cast<float>(world.wave) * 0.05F) * kindStats(creature.kind).damage *
           rulesFor(world.difficulty).damageScale;
}

static World bite(World world, const Creature& creature, const Goal& goal) {
    const float damage = creatureDamage(world, creature);
    if (!goal.tile) {
        world.playerHp -= 0.4F * damage;
        return world;
    }
    Structure& victim = world.structures.at(*goal.tile);
    victim.hp -= 0.25F * damage;
    victim.energy *= victim.kind == Kind::Beacon ? 0.995F : 1.0F;
    return world;
}

static World checkPlayerDeath(World world, bool wasAlive) {
    if (wasAlive && playerDead(world)) {
        world.playerHp = 0.0F;
        world.events.push_back({EventKind::PlayerDied, world.player, Element::Raw});
    }
    return world;
}

static World removeDestroyed(World world) {
    std::vector<std::pair<Tile, Kind>> destroyed;
    for (const auto& [tile, structure] : world.structures) {
        if (structure.hp <= 0.0F) {
            destroyed.emplace_back(tile, structure.kind);
        }
    }
    for (const auto& [tile, kind] : destroyed) {
        world = removeStructure(std::move(world), tile, EventKind::Destroyed);
        if (kind == Kind::Heart) {
            world = shatterHeart(std::move(world), tile);
        }
    }
    return world;
}

World moveCreatures(World world) {
    const bool wasAlive = !playerDead(world);
    const std::vector<LightSource> sources = lightSources(world);
    world = coolWalls(std::move(world));
    for (std::size_t i = 0; i < world.creatures.size(); ++i) {
        Creature creature = world.creatures[i];
        creature.hp -= 0.01F * lightFrom(sources, creature.pos);
        const std::optional<Goal> goal = creatureGoal(world, creature.pos);
        if (goal && distance(creature.pos, goal->pos) > 0.8F) {
            const Vec next = moveToward(creature.pos, goal->pos, creatureSpeed(world, creature));
            const WallStep moved = stepPastWalls(world, creature.pos, next);
            creature.pos = moved.pos;
            creature.slowTicks = std::max(0, creature.slowTicks - 1);
            if (moved.wall) {
                const float damage = 0.25F * creatureDamage(world, creature);
                world = biteWall(std::move(world), *moved.wall, damage);
            }
        } else if (goal) {
            world = bite(std::move(world), creature, *goal);
        }
        world.creatures[i] = creature;
    }
    world = removeDestroyed(std::move(world));
    world = checkPlayerDeath(std::move(world), wasAlive);
    return reapCreatures(std::move(world));
}

World ageBeams(World world) {
    for (Beam& beam : world.beams) {
        beam.ttl -= 1;
    }
    std::erase_if(world.beams, [](const Beam& beam) { return beam.ttl <= 0; });
    return world;
}

} // namespace ley
