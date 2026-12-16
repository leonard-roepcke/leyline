#include "io/save.hpp"

#include <cstring>
#include <type_traits>

namespace ley {

static constexpr std::uint32_t magic = 0x3359454CU;
static constexpr std::uint32_t legacyMagic = 0x3259454CU;

namespace {

struct Writer {
    std::vector<std::uint8_t> bytes;

    template <typename Value> void put(const Value& value) {
        static_assert(std::is_trivially_copyable_v<Value>);
        static_assert(std::has_unique_object_representations_v<Value> ||
                          std::is_floating_point_v<Value> || std::is_same_v<Value, Vec>,
                      "types with padding must be written field by field");
        const auto offset = bytes.size();
        bytes.resize(offset + sizeof(Value));
        std::memcpy(bytes.data() + offset, &value, sizeof(Value));
    }

    void putOrb(const Orb& orb) {
        put(orb.element);
        put(orb.power);
    }

    void putOrbs(const std::vector<Orb>& orbs) {
        put(static_cast<std::uint32_t>(orbs.size()));
        for (const Orb& orb : orbs) {
            putOrb(orb);
        }
    }

    void putMoving(const MovingOrb& moving) {
        putOrb(moving.orb);
        put(moving.tile);
        put(moving.progress);
    }

    void putCreature(const Creature& creature) {
        put(creature.pos);
        put(creature.hp);
        put(creature.maxHp);
        put(creature.slowTicks);
        put(creature.kind);
    }
};

struct Reader {
    const std::vector<std::uint8_t>& bytes;
    std::size_t offset = 0;
    bool ok = true;

    template <typename Value> Value get() {
        Value value{};
        if (offset + sizeof(Value) > bytes.size()) {
            ok = false;
            return value;
        }
        std::memcpy(&value, bytes.data() + offset, sizeof(Value));
        offset += sizeof(Value);
        return value;
    }

    std::uint32_t count() {
        const auto size = get<std::uint32_t>();
        if (size > bytes.size()) {
            ok = false;
            return 0;
        }
        return size;
    }

    Orb getOrb() {
        Orb orb;
        orb.element = get<Element>();
        orb.power = get<int>();
        return orb;
    }

    MovingOrb getMoving() {
        MovingOrb moving;
        moving.orb = getOrb();
        moving.tile = get<Tile>();
        moving.progress = get<float>();
        return moving;
    }

    Creature getCreature() {
        Creature creature;
        creature.pos = get<Vec>();
        creature.hp = get<float>();
        creature.maxHp = get<float>();
        creature.slowTicks = get<int>();
        creature.kind = get<CreatureKind>();
        return creature;
    }

    std::vector<Orb> getOrbs() {
        std::vector<Orb> orbs(count());
        for (Orb& orb : orbs) {
            orb = getOrb();
        }
        return orbs;
    }
};

void putStructureInplace(Writer& writer, const Structure& structure) {
    writer.put(structure.kind);
    writer.put(structure.dir);
    writer.put(structure.slot);
    writer.put(structure.hp);
    writer.put(structure.energy);
    writer.put(structure.timer);
    writer.put(structure.robin);
    writer.put(structure.tint);
    writer.putOrbs(structure.inputs);
    writer.putOrbs(structure.outputs);
}

Structure getStructure(Reader& reader) {
    Structure structure;
    structure.kind = reader.get<Kind>();
    structure.dir = reader.get<Dir>();
    structure.slot = reader.get<int>();
    structure.hp = reader.get<float>();
    structure.energy = reader.get<float>();
    structure.timer = reader.get<int>();
    structure.robin = reader.get<int>();
    structure.tint = reader.get<Element>();
    structure.inputs = reader.getOrbs();
    structure.outputs = reader.getOrbs();
    return structure;
}

void putHeaderInplace(Writer& writer, const World& world) {
    writer.put(magic);
    writer.put(world.seed);
    writer.put(world.tick);
    writer.put(world.player);
    writer.put(world.knowledge);
    writer.put(world.recipes);
    writer.put(world.wave);
    writer.put(world.difficulty);
    writer.put(world.playerHp);
    writer.put(world.deadTicks);
    writer.put(world.essence);
    writer.put(world.heartLevel);
    writer.put(world.demand.element);
    writer.put(world.demand.needed);
    writer.put(world.demand.delivered);
    writer.put(world.heartHome);
    writer.put(world.heartTimer);
}

Knowledge getLegacyKnowledge(Reader& reader, int kinds) {
    Knowledge knowledge;
    knowledge.runes = reader.get<std::array<bool, runeCount>>();
    for (int i = 0; i < kinds; ++i) {
        knowledge.kinds.at(static_cast<std::size_t>(i)) = reader.get<bool>();
    }
    return knowledge;
}

void getLegacyHeaderInplace(Reader& reader, World& world, int kinds) {
    world.seed = reader.get<std::uint64_t>();
    world.tick = reader.get<std::int64_t>();
    world.player = reader.get<Vec>();
    world.knowledge = getLegacyKnowledge(reader, kinds);
    world.recipes = reader.get<std::array<Recipe, glyphSlots>>();
    world.wave = reader.get<int>();
    world.difficulty = reader.get<Difficulty>();
    world.playerHp = reader.get<float>();
    world.deadTicks = reader.get<int>();
}

World withFreshEconomy(World world) {
    world.essence = startingEssence;
    world.heartLevel = 1;
    world.demand = demandFor(world.seed, 1);
    world.heartHome = tileAt(spawnPosition(world.seed));
    world.heartTimer = heartReformTicks - 1;
    world.knowledge.kinds.at(static_cast<std::size_t>(Kind::Wall)) = true;
    return world;
}

void getHeaderInplace(Reader& reader, World& world) {
    world.seed = reader.get<std::uint64_t>();
    world.tick = reader.get<std::int64_t>();
    world.player = reader.get<Vec>();
    world.knowledge = reader.get<Knowledge>();
    world.recipes = reader.get<std::array<Recipe, glyphSlots>>();
    world.wave = reader.get<int>();
    world.difficulty = reader.get<Difficulty>();
    world.playerHp = reader.get<float>();
    world.deadTicks = reader.get<int>();
    world.essence = reader.get<int>();
    world.heartLevel = reader.get<int>();
    world.demand.element = reader.get<Element>();
    world.demand.needed = reader.get<int>();
    world.demand.delivered = reader.get<int>();
    world.heartHome = reader.get<Tile>();
    world.heartTimer = reader.get<int>();
}

void putCollectionsInplace(Writer& writer, const World& world) {
    writer.put(static_cast<std::uint32_t>(world.terrainEdits.size()));
    for (const auto& [tile, terrain] : world.terrainEdits) {
        writer.put(tile);
        writer.put(terrain);
    }
    writer.put(static_cast<std::uint32_t>(world.takenRelics.size()));
    for (const Tile tile : world.takenRelics) {
        writer.put(tile);
    }
    writer.put(static_cast<std::uint32_t>(world.structures.size()));
    for (const auto& [tile, structure] : world.structures) {
        writer.put(tile);
        putStructureInplace(writer, structure);
    }
    writer.put(static_cast<std::uint32_t>(world.orbs.size()));
    for (const MovingOrb& moving : world.orbs) {
        writer.putMoving(moving);
    }
    writer.put(static_cast<std::uint32_t>(world.creatures.size()));
    for (const Creature& creature : world.creatures) {
        writer.putCreature(creature);
    }
}

void getCollectionsInplace(Reader& reader, World& world) {
    for (std::uint32_t i = reader.count(); i > 0 && reader.ok; --i) {
        const auto tile = reader.get<Tile>();
        world.terrainEdits[tile] = reader.get<Terrain>();
    }
    for (std::uint32_t i = reader.count(); i > 0 && reader.ok; --i) {
        world.takenRelics.insert(reader.get<Tile>());
    }
    for (std::uint32_t i = reader.count(); i > 0 && reader.ok; --i) {
        const auto tile = reader.get<Tile>();
        world.structures[tile] = getStructure(reader);
    }
    for (std::uint32_t i = reader.count(); i > 0 && reader.ok; --i) {
        world.orbs.push_back(reader.getMoving());
    }
    for (std::uint32_t i = reader.count(); i > 0 && reader.ok; --i) {
        world.creatures.push_back(reader.getCreature());
    }
}

} // namespace

std::vector<std::uint8_t> serialize(const World& world) {
    Writer writer;
    putHeaderInplace(writer, world);
    putCollectionsInplace(writer, world);
    return std::move(writer.bytes);
}

static std::optional<World> readWorld(const std::vector<std::uint8_t>& bytes, int legacyKinds) {
    Reader reader{bytes};
    const auto version = reader.get<std::uint32_t>();
    if (version != magic && version != legacyMagic) {
        return std::nullopt;
    }
    const bool legacy = version == legacyMagic;
    World world;
    if (legacy) {
        getLegacyHeaderInplace(reader, world, legacyKinds);
    } else {
        getHeaderInplace(reader, world);
    }
    getCollectionsInplace(reader, world);
    if (!reader.ok || reader.offset != bytes.size()) {
        return std::nullopt;
    }
    return legacy ? std::optional<World>{withFreshEconomy(std::move(world))} : world;
}

std::optional<World> deserialize(const std::vector<std::uint8_t>& bytes) {
    std::optional<World> world = readWorld(bytes, kindCount);
    return world ? world : readWorld(bytes, kindCount - 1);
}

} // namespace ley
