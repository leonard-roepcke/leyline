#include "render/bloom.hpp"

namespace ley {

static constexpr const char* bloomShader = R"(#version 330
in vec2 fragTexCoord;
in vec4 fragColor;
uniform sampler2D texture0;
uniform vec2 resolution;
out vec4 finalColor;
void main() {
    vec3 base = texture(texture0, fragTexCoord).rgb;
    vec3 glow = vec3(0.0);
    float total = 0.0;
    for (int ox = -5; ox <= 5; ox++) {
        for (int oy = -5; oy <= 5; oy++) {
            vec2 offset = vec2(float(ox), float(oy)) * 2.5 / resolution;
            vec3 tap = texture(texture0, fragTexCoord + offset).rgb;
            float weight = exp(-float(ox * ox + oy * oy) / 10.0);
            glow += max(tap - vec3(0.3), vec3(0.0)) * weight;
            total += weight;
        }
    }
    glow /= total;
    vec3 color = base + glow * 2.4;
    vec2 centered = fragTexCoord - vec2(0.5);
    float vignette = smoothstep(0.85, 0.25, length(centered));
    finalColor = vec4(color * mix(0.55, 1.0, vignette), 1.0);
}
)";

Bloom loadBloom(int width, int height) {
    Bloom bloom;
    bloom.shader = LoadShaderFromMemory(nullptr, bloomShader);
    bloom.resolutionLoc = GetShaderLocation(bloom.shader, "resolution");
    bloom.scene = LoadRenderTexture(width, height);
    SetTextureFilter(bloom.scene.texture, TEXTURE_FILTER_BILINEAR);
    return bloom;
}

Bloom resizeBloom(Bloom bloom, int width, int height) {
    if (bloom.scene.texture.width == width && bloom.scene.texture.height == height) {
        return bloom;
    }
    UnloadRenderTexture(bloom.scene);
    bloom.scene = LoadRenderTexture(width, height);
    SetTextureFilter(bloom.scene.texture, TEXTURE_FILTER_BILINEAR);
    return bloom;
}

void unloadBloom(const Bloom& bloom) {
    UnloadShader(bloom.shader);
    UnloadRenderTexture(bloom.scene);
}

void presentBloom(const Bloom& bloom) {
    const auto width = static_cast<float>(bloom.scene.texture.width);
    const auto height = static_cast<float>(bloom.scene.texture.height);
    const float resolution[2] = {width, height};
    SetShaderValue(bloom.shader, bloom.resolutionLoc, resolution, SHADER_UNIFORM_VEC2);
    BeginShaderMode(bloom.shader);
    DrawTextureRec(bloom.scene.texture, {0, 0, width, -height}, {0, 0}, WHITE);
    EndShaderMode();
}

} // namespace ley
