#pragma once

#include <array>
#include <cstdint>
#include <map>
#include <memory>
#include <optional>
#include <vector>

#include "core/world.hpp"

namespace ley {

struct Sink {
    int network = 0;
    Tile tile;
    std::vector<std::pair<int, Dir>> entries;
    std::vector<std::pair<int, std::uint8_t>> trail;
};

struct FlowTopology {
    std::vector<Tile> tiles;
    std::vector<std::array<int, 4>> next;
    std::vector<int> network;
    std::vector<int> networkRank;
    std::vector<bool> networkDrains;
    std::map<Tile, int> producerRank;
    std::vector<Sink> sinks;
    std::vector<std::uint8_t> links;
    std::vector<std::uint8_t> spill;
};

struct FlowRoutes {
    std::vector<std::uint8_t> links;
    std::vector<std::uint8_t> exits;
    std::vector<std::uint8_t> spill;
};

struct Link {
    Tile from;
    Tile to;
    Element element = Element::Raw;
    bool open = false;
};

constexpr std::uint8_t dirBit(Dir dir) {
    return static_cast<std::uint8_t>(1U << static_cast<unsigned>(dir));
}

bool producesOrbs(Kind kind);
bool acceptsOrbs(Kind kind);
bool hasRoom(const Structure& structure);
std::shared_ptr<const FlowTopology> flowTopology(const World& world);
int connectorIndex(const FlowTopology& topology, Tile tile);
bool canFeed(const World& world, const FlowTopology& topology, Tile from, Tile to);
FlowRoutes flowRoutes(const World& world, const FlowTopology& topology);
Element emittedElement(const World& world, Tile tile, const Structure& producer);
std::vector<Link> activeLinks(const World& world, const FlowTopology& topology);

} // namespace ley
