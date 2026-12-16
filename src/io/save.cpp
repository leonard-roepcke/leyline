#include "io/save.hpp"

#include <cstring>
#include <type_traits>

namespace ley {

static constexpr std::uint32_t magic = 0x3159454CU;

namespace {

struct Writer {
    std::vector<std::uint8_t> bytes;

    template <typename Value> void put(const Value& value) {
        static_assert(std::is_trivially_copyable_v<Value>);
        const auto offset = bytes.size();
        bytes.resize(offset + sizeof(Value));
        std::memcpy(bytes.data() + offset, &value, sizeof(Value));
    }

    void putOrbs(const std::vector<Orb>& orbs) {
        put(static_cast<std::uint32_t>(orbs.size()));
        for (const Orb& orb : orbs) {
            put(orb);
        }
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

    std::vector<Orb> getOrbs() {
        std::vector<Orb> orbs(count());
        for (Orb& orb : orbs) {
            orb = get<Orb>();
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
}

void getHeaderInplace(Reader& reader, World& world) {
    world.seed = reader.get<std::uint64_t>();
    world.tick = reader.get<std::int64_t>();
    world.player = reader.get<Vec>();
    world.knowledge = reader.get<Knowledge>();
    world.recipes = reader.get<std::array<Recipe, glyphSlots>>();
    world.wave = reader.get<int>();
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
        writer.put(moving);
    }
    writer.put(static_cast<std::uint32_t>(world.creatures.size()));
    for (const Creature& creature : world.creatures) {
        writer.put(creature);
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
        world.orbs.push_back(reader.get<MovingOrb>());
    }
    for (std::uint32_t i = reader.count(); i > 0 && reader.ok; --i) {
        world.creatures.push_back(reader.get<Creature>());
    }
}

} // namespace

std::vector<std::uint8_t> serialize(const World& world) {
    Writer writer;
    putHeaderInplace(writer, world);
    putCollectionsInplace(writer, world);
    return std::move(writer.bytes);
}

std::optional<World> deserialize(const std::vector<std::uint8_t>& bytes) {
    Reader reader{bytes};
    if (reader.get<std::uint32_t>() != magic) {
        return std::nullopt;
    }
    World world;
    getHeaderInplace(reader, world);
    getCollectionsInplace(reader, world);
    if (!reader.ok || reader.offset != bytes.size()) {
        return std::nullopt;
    }
    return world;
}

} // namespace ley
