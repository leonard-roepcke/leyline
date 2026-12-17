#include "core/connectors.hpp"

#include <algorithm>
#include <memory>

#include "core/systems.hpp"

namespace ley {

static constexpr int unranked = 1 << 30;
static constexpr int orphanRank = 1 << 20;

bool producesOrbs(Kind kind) {
    using enum Kind;
    return kind == Well || kind == Glyph || kind == Infuser || kind == Combiner ||
           kind == Condenser;
}

bool acceptsOrbs(Kind kind) {
    return kind != Kind::Path && inputCapacity(kind) > 0;
}

bool hasRoom(const Structure& structure) {
    return static_cast<int>(structure.inputs.size()) < inputCapacity(structure.kind);
}

static int indexIn(const std::vector<Tile>& tiles, Tile tile) {
    const auto found = std::ranges::lower_bound(tiles, tile);
    return found != tiles.end() && *found == tile ? static_cast<int>(found - tiles.begin()) : -1;
}

int connectorIndex(const FlowTopology& topology, Tile tile) {
    return indexIn(topology.tiles, tile);
}

static std::vector<Tile> tilesOf(const World& world, bool connectors) {
    std::vector<Tile> tiles;
    for (const auto& [tile, structure] : world.structures) {
        if ((structure.kind == Kind::Path) == connectors &&
            (connectors || producesOrbs(structure.kind))) {
            tiles.push_back(tile);
        }
    }
    return tiles;
}

static std::vector<std::array<int, 4>> neighbors(const std::vector<Tile>& tiles) {
    std::vector<std::array<int, 4>> next(tiles.size());
    for (std::size_t i = 0; i < tiles.size(); ++i) {
        for (const Dir dir : allDirs) {
            next[i][static_cast<std::size_t>(dir)] = indexIn(tiles, neighbor(tiles[i], dir));
        }
    }
    return next;
}

static std::vector<int> labelNetworks(const std::vector<std::array<int, 4>>& next) {
    std::vector<int> label(next.size(), -1);
    int count = 0;
    std::vector<int> stack;
    for (std::size_t i = 0; i < next.size(); ++i) {
        if (label[i] >= 0) {
            continue;
        }
        label[i] = count;
        stack.push_back(static_cast<int>(i));
        while (!stack.empty()) {
            const auto current = static_cast<std::size_t>(stack.back());
            stack.pop_back();
            for (const int other : next[current]) {
                if (other >= 0 && label[static_cast<std::size_t>(other)] < 0) {
                    label[static_cast<std::size_t>(other)] = count;
                    stack.push_back(other);
                }
            }
        }
        ++count;
    }
    return label;
}

using Edges = std::vector<std::vector<int>>;

static Edges nodeEdges(const FlowTopology& topology, const std::vector<Tile>& producers,
                       int networks) {
    Edges edges(static_cast<std::size_t>(networks) + producers.size());
    for (std::size_t i = 0; i < producers.size(); ++i) {
        const auto node = static_cast<std::size_t>(networks) + i;
        for (const Dir dir : allDirs) {
            const Tile near = neighbor(producers[i], dir);
            const int connector = connectorIndex(topology, near);
            const int producer = indexIn(producers, near);
            if (connector >= 0) {
                const int net = topology.network[static_cast<std::size_t>(connector)];
                edges[node].push_back(net);
                edges[static_cast<std::size_t>(net)].push_back(static_cast<int>(node));
            } else if (producer >= 0) {
                edges[node].push_back(networks + producer);
            }
        }
    }
    return edges;
}

static void spreadInplace(const Edges& edges, std::vector<int>& ranks, std::vector<int> queue) {
    for (std::size_t head = 0; head < queue.size(); ++head) {
        const int rank = ranks[static_cast<std::size_t>(queue[head])];
        for (const int other : edges[static_cast<std::size_t>(queue[head])]) {
            if (ranks[static_cast<std::size_t>(other)] == unranked) {
                ranks[static_cast<std::size_t>(other)] = rank + 1;
                queue.push_back(other);
            }
        }
    }
}

static std::vector<int> rankNodes(const World& world, const Edges& edges,
                                  const std::vector<Tile>& producers, int networks) {
    std::vector<int> ranks(edges.size(), unranked);
    std::vector<int> wells;
    for (std::size_t i = 0; i < producers.size(); ++i) {
        if (world.structures.at(producers[i]).kind == Kind::Well) {
            ranks[static_cast<std::size_t>(networks) + i] = 0;
            wells.push_back(networks + static_cast<int>(i));
        }
    }
    spreadInplace(edges, ranks, wells);
    for (std::size_t i = 0; i < producers.size(); ++i) {
        const auto node = static_cast<std::size_t>(networks) + i;
        if (ranks[node] == unranked) {
            ranks[node] = orphanRank;
            spreadInplace(edges, ranks, {static_cast<int>(node)});
        }
    }
    return ranks;
}

static std::optional<int> rankAt(const FlowTopology& topology, Tile tile) {
    const int connector = connectorIndex(topology, tile);
    if (connector >= 0) {
        const auto net =
            static_cast<std::size_t>(topology.network[static_cast<std::size_t>(connector)]);
        return topology.networkRank[net];
    }
    const auto found = topology.producerRank.find(tile);
    return found == topology.producerRank.end() ? std::nullopt : std::optional{found->second};
}

static bool downstream(const FlowTopology& topology, const Structure& target, Tile tile, int rank) {
    if (!acceptsOrbs(target.kind)) {
        return false;
    }
    return !producesOrbs(target.kind) || rankAt(topology, tile).value_or(unranked) > rank;
}

static void collectSinksInplace(const World& world, FlowTopology& topology) {
    std::map<std::pair<int, Tile>, std::size_t> found;
    for (std::size_t i = 0; i < topology.tiles.size(); ++i) {
        const int net = topology.network[i];
        for (const Dir dir : allDirs) {
            const Tile near = neighbor(topology.tiles[i], dir);
            const Structure* target = structureAt(world, near);
            const auto rank = topology.networkRank[static_cast<std::size_t>(net)];
            if (target == nullptr || !downstream(topology, *target, near, rank)) {
                continue;
            }
            const auto [entry, fresh] = found.try_emplace({net, near}, topology.sinks.size());
            if (fresh) {
                topology.sinks.push_back({net, near, {}, {}});
            }
            topology.sinks[entry->second].entries.emplace_back(static_cast<int>(i), dir);
            topology.networkDrains[static_cast<std::size_t>(net)] = true;
        }
    }
}

bool canFeed(const World& world, const FlowTopology& topology, Tile from, Tile to) {
    const auto source = topology.producerRank.find(from);
    if (source == topology.producerRank.end()) {
        return false;
    }
    const int connector = connectorIndex(topology, to);
    if (connector >= 0) {
        const auto net =
            static_cast<std::size_t>(topology.network[static_cast<std::size_t>(connector)]);
        return topology.networkRank[net] > source->second && topology.networkDrains[net];
    }
    const Structure* target = structureAt(world, to);
    return target != nullptr && downstream(topology, *target, to, source->second);
}

static std::vector<std::pair<int, std::uint8_t>>
traceSink(const FlowTopology& topology, const Sink& sink, std::vector<std::uint8_t>& bits) {
    std::vector<int> queue;
    std::vector<int> dist(topology.tiles.size(), -1);
    for (const auto& [connector, dir] : sink.entries) {
        bits[static_cast<std::size_t>(connector)] |= dirBit(dir);
        if (dist[static_cast<std::size_t>(connector)] < 0) {
            dist[static_cast<std::size_t>(connector)] = 0;
            queue.push_back(connector);
        }
    }
    for (std::size_t head = 0; head < queue.size(); ++head) {
        const auto current = static_cast<std::size_t>(queue[head]);
        for (const Dir dir : allDirs) {
            const int other = topology.next[current][static_cast<std::size_t>(dir)];
            if (other < 0) {
                continue;
            }
            auto& reach = dist[static_cast<std::size_t>(other)];
            if (reach < 0) {
                reach = dist[current] + 1;
                queue.push_back(other);
            }
            if (reach == dist[current] + 1) {
                bits[static_cast<std::size_t>(other)] |= dirBit(opposite(dir));
            }
        }
    }
    std::vector<std::pair<int, std::uint8_t>> trail;
    for (const int connector : queue) {
        trail.emplace_back(connector, bits[static_cast<std::size_t>(connector)]);
        bits[static_cast<std::size_t>(connector)] = 0;
    }
    return trail;
}

static bool upstreamOf(const FlowTopology& topology, Tile tile, std::size_t connector) {
    const auto source = topology.producerRank.find(tile);
    const auto net = static_cast<std::size_t>(topology.network[connector]);
    return source != topology.producerRank.end() && source->second < topology.networkRank[net];
}

static std::vector<std::uint8_t> connectorLinks(const FlowTopology& topology) {
    std::vector<std::uint8_t> links(topology.tiles.size(), 0);
    for (std::size_t i = 0; i < topology.tiles.size(); ++i) {
        for (const Dir dir : allDirs) {
            const Tile near = neighbor(topology.tiles[i], dir);
            const bool linked = topology.next[i][static_cast<std::size_t>(dir)] >= 0 ||
                                upstreamOf(topology, near, i);
            links[i] |= linked ? dirBit(dir) : 0U;
        }
    }
    return links;
}

static FlowTopology buildTopology(const World& world) {
    FlowTopology topology;
    topology.tiles = tilesOf(world, true);
    topology.next = neighbors(topology.tiles);
    topology.network = labelNetworks(topology.next);
    const int networks =
        topology.network.empty() ? 0 : *std::ranges::max_element(topology.network) + 1;
    const std::vector<Tile> producers = tilesOf(world, false);
    const Edges edges = nodeEdges(topology, producers, networks);
    const std::vector<int> ranks = rankNodes(world, edges, producers, networks);
    topology.networkRank.assign(ranks.begin(), ranks.begin() + networks);
    for (std::size_t i = 0; i < producers.size(); ++i) {
        topology.producerRank[producers[i]] = ranks[static_cast<std::size_t>(networks) + i];
    }
    topology.networkDrains.assign(static_cast<std::size_t>(networks), false);
    collectSinksInplace(world, topology);
    topology.links = connectorLinks(topology);
    topology.spill.assign(topology.tiles.size(), 0);
    std::vector<std::uint8_t> bits(topology.tiles.size(), 0);
    for (Sink& sink : topology.sinks) {
        sink.trail = traceSink(topology, sink, bits);
        for (const auto& [connector, mask] : sink.trail) {
            topology.spill[static_cast<std::size_t>(connector)] |= mask;
            topology.links[static_cast<std::size_t>(connector)] |= mask;
        }
    }
    return topology;
}

using Layout = std::vector<std::pair<Tile, Kind>>;

static Layout layoutOf(const World& world) {
    Layout layout;
    layout.reserve(world.structures.size());
    for (const auto& [tile, structure] : world.structures) {
        layout.emplace_back(tile, structure.kind);
    }
    return layout;
}

std::shared_ptr<const FlowTopology> flowTopology(const World& world) {
    thread_local Layout cachedLayout;
    thread_local std::shared_ptr<const FlowTopology> cached;
    Layout layout = layoutOf(world);
    if (cached == nullptr || layout != cachedLayout) {
        cached = std::make_shared<const FlowTopology>(buildTopology(world));
        cachedLayout = std::move(layout);
    }
    return cached;
}

FlowRoutes flowRoutes(const World& world, const FlowTopology& topology) {
    FlowRoutes routes{topology.links, std::vector<std::uint8_t>(topology.tiles.size(), 0),
                      topology.spill};
    for (const Sink& sink : topology.sinks) {
        if (!hasRoom(world.structures.at(sink.tile))) {
            continue;
        }
        for (const auto& [connector, mask] : sink.trail) {
            routes.exits[static_cast<std::size_t>(connector)] |= mask;
        }
    }
    return routes;
}

Element emittedElement(const World& world, Tile tile, const Structure& producer) {
    if (producer.kind == Kind::Well) {
        return wellOrb(world, tile).element;
    }
    return producer.outputs.empty() ? producer.tint : producer.outputs.front().element;
}

static std::map<Tile, Element> orbElements(const World& world) {
    std::map<Tile, Element> elements;
    for (const MovingOrb& moving : world.orbs) {
        elements[moving.tile] = moving.orb.element;
    }
    return elements;
}

std::vector<Link> activeLinks(const World& world, const FlowTopology& topology) {
    std::vector<Link> links;
    for (const auto& [tile, rank] : topology.producerRank) {
        const Structure& producer = world.structures.at(tile);
        for (const Dir dir : allDirs) {
            const Tile near = neighbor(tile, dir);
            if (!canFeed(world, topology, tile, near)) {
                continue;
            }
            const Structure& target = world.structures.at(near);
            const bool open = target.kind == Kind::Path || hasRoom(target);
            links.push_back({tile, near, emittedElement(world, tile, producer), open});
        }
    }
    const std::map<Tile, Element> carried = orbElements(world);
    for (const Sink& sink : topology.sinks) {
        const bool open = hasRoom(world.structures.at(sink.tile));
        for (const auto& [connector, dir] : sink.entries) {
            const Tile from = topology.tiles[static_cast<std::size_t>(connector)];
            const auto orb = carried.find(from);
            const Element element = orb == carried.end() ? Element::Raw : orb->second;
            links.push_back({from, sink.tile, element, open});
        }
    }
    return links;
}

} // namespace ley
