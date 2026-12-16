#pragma once

#include <raylib.h>

namespace ley {

struct Bloom {
    Shader blur{};
    Shader composite{};
    int directionLoc = -1;
    int thresholdLoc = -1;
    int glowLoc = -1;
    int desaturateLoc = -1;
    int edgeLoc = -1;
    RenderTexture2D scene{};
    RenderTexture2D blurA{};
    RenderTexture2D blurB{};
};

struct Grade {
    float desaturate = 0;
    Color edge = BLANK;
};

Bloom loadBloom(int width, int height);
Bloom resizeBloom(Bloom bloom, int width, int height);
void unloadBloom(const Bloom& bloom);
void prepareBloom(const Bloom& bloom);
void presentBloom(const Bloom& bloom, const Grade& grade);

} // namespace ley
