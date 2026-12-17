#pragma once

#include <cstdint>
#include <utility>
#include <vector>

#include "core/world.hpp"

namespace ley {

enum class FlourishKind : std::uint8_t { Nova, Digest, Bounty, Unlock, Shatter };

struct Flourish {
    FlourishKind kind = FlourishKind::Digest;
    Vec pos;
    Element element = Element::Raw;
    float age = 0;
    int value = 0;
};

struct Flourishes {
    std::vector<Flourish> items;
};

float flourishDuration(FlourishKind kind);
Flourishes spawnFlourishes(Flourishes fx, const std::vector<Event>& events);
Flourishes ageFlourishes(Flourishes fx, float dt);
float shakeStrength(const Flourishes& fx);

struct MachineCycle {
    float progress = 1;
    bool working = false;
    bool starved = true;
};

MachineCycle machineCycle(const Structure& structure);
float stampLift(float progress);
float burstAmount(float progress);
int filledShards(const World& world);
float gameOverProgress(float age);

struct Counter {
    float shown = 0;
    float bump = 0;
    float drain = 0;
    int last = 0;
};

Counter startCounter(int value);
Counter followCounter(Counter counter, int value, float dt);
int shownValue(const Counter& counter);

std::vector<int> digitsOf(int value);
unsigned segmentMask(int digit);
bool segmentLit(int digit, int segment);
float digitsWidth(int count, float height);

float heartbeat(float time);
int orbitRings(int level);
float reformProgress(int heartTimer);
float demandProgress(const Demand& demand);
float digestProgress(int timer, Kind kind);
std::pair<Element, Element> elementParts(Element element);

inline constexpr int sparkCount = 5;
inline constexpr float sparkFlight = 0.8F;
float sparkProgress(float age, int index);
Vec sparkPoint(Vec from, Vec to, float progress, float bend);

} // namespace ley
