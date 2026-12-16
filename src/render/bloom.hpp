#pragma once

#include <raylib.h>

namespace ley {

struct Bloom {
    Shader shader{};
    int resolutionLoc = -1;
    RenderTexture2D scene{};
};

Bloom loadBloom(int width, int height);
Bloom resizeBloom(Bloom bloom, int width, int height);
void unloadBloom(const Bloom& bloom);
void presentBloom(const Bloom& bloom);

} // namespace ley
