#include <algorithm>
#include <cmath>
#include <numeric>
#include <set>

#include "core/systems.hpp"

namespace ley {

static constexpr float orbSpeed = 0.06F;
static constexpr int maxGlyphOutputs = 8;

int inputCapacity(Kind kind) {
    switch (kind) {
    case Kind::Path:
    case Kind::Well:
        return 0;
    case Kind::Glyph:
        return 4;
    default:
        return 6;
    }
}

static std::set<Tile> occupiedTiles(const World& world) {
    std::set<Tile> occupied;
    for (const MovingOrb& moving : world.orbs) {
        occupied.insert(moving.tile);
    }
    return occupied;
}

static bool pathLeadsAway(const World& world, Tile from, Dir dir) {
    const Structure* target = structureAt(world, neighbor(from, dir));
    return target != nullptr && target->kind == Kind::Path && target->dir == dir;
}

static bool isConsumer(Kind kind) {
    return kind == Kind::Tower || kind == Kind::Beacon || kind == Kind::Grower ||
           kind == Kind::Portal || kind == Kind::Heart;
}

static bool feedConsumerInplace(World& world, Tile target, const Orb& orb) {
    const auto found = world.structures.find(target);
    if (found == world.structures.end() || !isConsumer(found->second.kind)) {
        return false;
    }
    Structure& consumer = found->second;
    if (static_cast<int>(consumer.inputs.size()) >= inputCapacity(consumer.kind)) {
        return false;
    }
    consumer.inputs.push_back(orb);
    return true;
}

static void emitInplace(World& world, Tile tile, std::set<Tile>& occupied) {
    Structure& source = world.structures.at(tile);
    for (int attempt = 0; attempt < 4 && !source.outputs.empty(); ++attempt) {
        const Dir dir = allDirs[(source.robin + attempt) % 4];
        const Tile target = neighbor(tile, dir);
        const Orb orb = source.outputs.front();
        const bool onPath = pathLeadsAway(world, tile, dir) && !occupied.contains(target);
        if (!onPath && !feedConsumerInplace(world, target, orb)) {
            continue;
        }
        if (onPath) {
            world.orbs.push_back({orb, target, 0.0F});
            occupied.insert(target);
        }
        source.outputs.erase(source.outputs.begin());
        source.robin = (source.robin + attempt + 1) % 4;
        return;
    }
}

World runWells(World world) {
    std::set<Tile> occupied = occupiedTiles(world);
    for (auto& [tile, structure] : world.structures) {
        if (structure.kind != Kind::Well) {
            continue;
        }
        structure.timer -= 1;
        if (structure.timer <= 0 && structure.outputs.size() < 2) {
            const int produced = static_cast<int>(structure.energy);
            structure.outputs.push_back({wellElement(world, tile, produced), 4});
            structure.energy = static_cast<float>((produced + 1) % 2);
            structure.timer = wellPeriodAt(world, tile);
        }
        emitInplace(world, tile, occupied);
    }
    return world;
}

enum class Advance : std::uint8_t { Stay, Moved, Absorbed };

static Advance advanceInplace(World& world, MovingOrb& moving, std::set<Tile>& occupied) {
    const Structure* current = structureAt(world, moving.tile);
    if (current == nullptr || current->kind != Kind::Path) {
        return Advance::Stay;
    }
    const Dir dir = current->dir;
    const Tile target = neighbor(moving.tile, dir);
    const auto found = world.structures.find(target);
    if (found == world.structures.end()) {
        return Advance::Stay;
    }
    Structure& next = found->second;
    if (next.kind == Kind::Path) {
        if (next.dir == opposite(dir) || occupied.contains(target)) {
            return Advance::Stay;
        }
        occupied.erase(moving.tile);
        occupied.insert(target);
        moving.tile = target;
        moving.progress -= 1.0F;
        return Advance::Moved;
    }
    if (static_cast<int>(next.inputs.size()) >= inputCapacity(next.kind)) {
        return Advance::Stay;
    }
    next.inputs.push_back(moving.orb);
    occupied.erase(moving.tile);
    return Advance::Absorbed;
}

World moveOrbs(World world) {
    std::set<Tile> occupied = occupiedTiles(world);
    std::vector<std::size_t> order(world.orbs.size());
    std::iota(order.begin(), order.end(), std::size_t{0});
    std::ranges::stable_sort(order, [&world](std::size_t left, std::size_t right) {
        return world.orbs[left].progress > world.orbs[right].progress;
    });
    std::vector<bool> absorbed(world.orbs.size(), false);
    for (const std::size_t index : order) {
        MovingOrb& moving = world.orbs[index];
        moving.progress += orbSpeed;
        if (moving.progress < 1.0F) {
            continue;
        }
        const Advance result = advanceInplace(world, moving, occupied);
        absorbed[index] = result == Advance::Absorbed;
        if (result == Advance::Stay) {
            moving.progress = 1.0F;
        }
    }
    std::vector<MovingOrb> kept;
    for (std::size_t i = 0; i < world.orbs.size(); ++i) {
        if (!absorbed[i]) {
            kept.push_back(world.orbs[i]);
        }
    }
    world.orbs = std::move(kept);
    return world;
}

static Structure processGlyph(Structure glyph, const Recipe& recipe) {
    if (glyph.timer > 0) {
        glyph.timer -= 1;
        return glyph;
    }
    const auto arity = static_cast<std::size_t>(recipeArity(recipe));
    if (!glyph.outputs.empty() || glyph.inputs.size() < arity) {
        return glyph;
    }
    const auto split = glyph.inputs.begin() + static_cast<std::ptrdiff_t>(arity);
    std::vector<Orb> taken(glyph.inputs.begin(), split);
    glyph.inputs.erase(glyph.inputs.begin(), split);
    glyph.outputs = applyRecipe(recipe, std::move(taken));
    if (glyph.outputs.size() > maxGlyphOutputs) {
        glyph.outputs.resize(maxGlyphOutputs);
    }
    if (!glyph.outputs.empty()) {
        glyph.tint = glyph.outputs.front().element;
    }
    glyph.timer = recipeTicks(recipe);
    return glyph;
}

World runGlyphs(World world) {
    std::set<Tile> occupied = occupiedTiles(world);
    for (auto& [tile, structure] : world.structures) {
        if (structure.kind != Kind::Glyph) {
            continue;
        }
        const auto slot = static_cast<std::size_t>(std::clamp(structure.slot, 0, glyphSlots - 1));
        structure = processGlyph(std::move(structure), world.recipes[slot]);
        emitInplace(world, tile, occupied);
    }
    return world;
}

} // namespace ley
