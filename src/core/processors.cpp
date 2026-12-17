#include <algorithm>

#include "core/systems.hpp"

namespace ley {

static Structure infuse(Structure infuser) {
    const Orb orb = infuser.inputs.front();
    infuser.inputs.erase(infuser.inputs.begin());
    infuser.outputs.push_back({react(orb.element, infuser.tint), orb.power});
    return infuser;
}

static Structure dropOldestWhenFull(Structure structure) {
    if (static_cast<int>(structure.inputs.size()) >= inputCapacity(structure.kind)) {
        structure.inputs.erase(structure.inputs.begin());
    }
    return structure;
}

static Structure combine(Structure combiner) {
    std::erase_if(combiner.inputs, [](const Orb& orb) { return !isBaseElement(orb.element); });
    for (std::size_t first = 0; first < combiner.inputs.size(); ++first) {
        for (std::size_t second = first + 1; second < combiner.inputs.size(); ++second) {
            const Orb left = combiner.inputs[first];
            const Orb right = combiner.inputs[second];
            if (left.element == right.element) {
                continue;
            }
            combiner.inputs.erase(combiner.inputs.begin() + static_cast<std::ptrdiff_t>(second));
            combiner.inputs.erase(combiner.inputs.begin() + static_cast<std::ptrdiff_t>(first));
            combiner.outputs.push_back(
                {react(left.element, right.element), std::min(left.power, right.power)});
            combiner.tint = combiner.outputs.back().element;
            return combiner;
        }
    }
    return dropOldestWhenFull(std::move(combiner));
}

static bool condensable(const Orb& first, const Orb& second) {
    return first.element == second.element && orbTier(first) == orbTier(second);
}

static std::vector<Orb> withoutMatches(const std::vector<Orb>& orbs, const Orb& like, int count) {
    std::vector<Orb> kept;
    for (const Orb& orb : orbs) {
        if (count > 0 && condensable(like, orb)) {
            count -= 1;
            continue;
        }
        kept.push_back(orb);
    }
    return kept;
}

static Structure condense(Structure condenser) {
    for (std::size_t first = 0; first < condenser.inputs.size(); ++first) {
        const Orb orb = condenser.inputs[first];
        if (orbTier(orb) == LeylineTier::Gold) {
            condenser.inputs.erase(condenser.inputs.begin() + static_cast<std::ptrdiff_t>(first));
            condenser.outputs.push_back(orb);
            return condenser;
        }
        const auto matches = std::ranges::count_if(
            condenser.inputs, [&orb](const Orb& other) { return condensable(orb, other); });
        if (matches < 3) {
            continue;
        }
        condenser.inputs = withoutMatches(condenser.inputs, orb, 3);
        const auto next = static_cast<LeylineTier>(static_cast<int>(orbTier(orb)) + 1);
        condenser.outputs.push_back({orb.element, tierPower(next)});
        condenser.tint = orb.element;
        return condenser;
    }
    return dropOldestWhenFull(std::move(condenser));
}

static Structure process(Structure structure) {
    if (structure.timer > 0) {
        structure.timer -= 1;
        return structure;
    }
    if (!structure.outputs.empty() || structure.inputs.empty()) {
        return structure;
    }
    const std::size_t before = structure.outputs.size();
    switch (structure.kind) {
    case Kind::Infuser:
        structure = infuse(std::move(structure));
        break;
    case Kind::Combiner:
        structure = combine(std::move(structure));
        break;
    default:
        structure = condense(std::move(structure));
        break;
    }
    if (structure.outputs.size() > before) {
        structure.timer = digestTicks(structure.kind);
    }
    return structure;
}

static bool processes(Kind kind) {
    return kind == Kind::Infuser || kind == Kind::Combiner || kind == Kind::Condenser;
}

World runProcessors(World world) {
    for (auto& [tile, structure] : world.structures) {
        if (processes(structure.kind)) {
            structure = process(std::move(structure));
        }
    }
    for (const Kind kind : {Kind::Infuser, Kind::Combiner, Kind::Condenser}) {
        world = emitOutputs(std::move(world), kind);
    }
    return world;
}

} // namespace ley
