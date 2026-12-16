#include "render/bloom.hpp"

namespace ley {

static constexpr int downscale = 4;

static constexpr const char* blurShader = R"(#version 330
in vec2 fragTexCoord;
uniform sampler2D texture0;
uniform vec2 direction;
uniform float threshold;
out vec4 finalColor;
void main() {
    const float weights[5] = float[](0.227, 0.194, 0.121, 0.054, 0.016);
    vec3 sum = max(texture(texture0, fragTexCoord).rgb - vec3(threshold), vec3(0.0)) * weights[0];
    for (int tap = 1; tap < 5; tap++) {
        vec2 offset = direction * float(tap);
        sum += max(texture(texture0, fragTexCoord + offset).rgb - vec3(threshold), vec3(0.0)) * weights[tap];
        sum += max(texture(texture0, fragTexCoord - offset).rgb - vec3(threshold), vec3(0.0)) * weights[tap];
    }
    finalColor = vec4(sum, 1.0);
}
)";

static constexpr const char* compositeShader = R"(#version 330
in vec2 fragTexCoord;
uniform sampler2D texture0;
uniform sampler2D glowTexture;
uniform float desaturate;
uniform vec4 edge;
out vec4 finalColor;
void main() {
    vec3 base = texture(texture0, fragTexCoord).rgb;
    vec3 glow = texture(glowTexture, fragTexCoord).rgb;
    vec2 centered = fragTexCoord - vec2(0.5);
    float vignette = smoothstep(0.85, 0.25, length(centered));
    vec3 color = (base + glow * 2.6) * mix(0.55, 1.0, vignette);
    float luma = dot(color, vec3(0.299, 0.587, 0.114));
    color = mix(color, vec3(luma), desaturate) * (1.0 - 0.55 * desaturate);
    float rim = smoothstep(0.28, 0.78, length(centered * vec2(1.0, 0.85)));
    color = mix(color, edge.rgb, clamp(rim * edge.a * 1.4, 0.0, 1.0));
    finalColor = vec4(color, 1.0);
}
)";

static RenderTexture2D smoothTarget(int width, int height) {
    RenderTexture2D target = LoadRenderTexture(width, height);
    SetTextureFilter(target.texture, TEXTURE_FILTER_BILINEAR);
    return target;
}

static void loadTargets(Bloom& bloom, int width, int height) {
    bloom.scene = smoothTarget(width, height);
    bloom.blurA = smoothTarget(width / downscale, height / downscale);
    bloom.blurB = smoothTarget(width / downscale, height / downscale);
}

static void unloadTargets(const Bloom& bloom) {
    UnloadRenderTexture(bloom.scene);
    UnloadRenderTexture(bloom.blurA);
    UnloadRenderTexture(bloom.blurB);
}

Bloom loadBloom(int width, int height) {
    Bloom bloom;
    bloom.blur = LoadShaderFromMemory(nullptr, blurShader);
    bloom.composite = LoadShaderFromMemory(nullptr, compositeShader);
    bloom.directionLoc = GetShaderLocation(bloom.blur, "direction");
    bloom.thresholdLoc = GetShaderLocation(bloom.blur, "threshold");
    bloom.glowLoc = GetShaderLocation(bloom.composite, "glowTexture");
    bloom.desaturateLoc = GetShaderLocation(bloom.composite, "desaturate");
    bloom.edgeLoc = GetShaderLocation(bloom.composite, "edge");
    loadTargets(bloom, width, height);
    return bloom;
}

Bloom resizeBloom(Bloom bloom, int width, int height) {
    if (bloom.scene.texture.width == width && bloom.scene.texture.height == height) {
        return bloom;
    }
    unloadTargets(bloom);
    loadTargets(bloom, width, height);
    return bloom;
}

void unloadBloom(const Bloom& bloom) {
    UnloadShader(bloom.blur);
    UnloadShader(bloom.composite);
    unloadTargets(bloom);
}

static void blurPass(const Bloom& bloom, const Texture2D& source, const RenderTexture2D& target,
                     float directionX, float directionY, float threshold) {
    const auto width = static_cast<float>(target.texture.width);
    const auto height = static_cast<float>(target.texture.height);
    const float direction[2] = {directionX / width, directionY / height};
    BeginTextureMode(target);
    ClearBackground(BLACK);
    BeginShaderMode(bloom.blur);
    SetShaderValue(bloom.blur, bloom.directionLoc, direction, SHADER_UNIFORM_VEC2);
    SetShaderValue(bloom.blur, bloom.thresholdLoc, &threshold, SHADER_UNIFORM_FLOAT);
    const Rectangle sourceRect{0, 0, static_cast<float>(source.width),
                               -static_cast<float>(source.height)};
    DrawTexturePro(source, sourceRect, {0, 0, width, height}, {0, 0}, 0, WHITE);
    EndShaderMode();
    EndTextureMode();
}

void prepareBloom(const Bloom& bloom) {
    blurPass(bloom, bloom.scene.texture, bloom.blurA, 1.5F, 0.0F, 0.3F);
    blurPass(bloom, bloom.blurA.texture, bloom.blurB, 0.0F, 1.5F, 0.0F);
    blurPass(bloom, bloom.blurB.texture, bloom.blurA, 3.0F, 0.0F, 0.0F);
    blurPass(bloom, bloom.blurA.texture, bloom.blurB, 0.0F, 3.0F, 0.0F);
}

void presentBloom(const Bloom& bloom, const Grade& grade) {
    const auto width = static_cast<float>(bloom.scene.texture.width);
    const auto height = static_cast<float>(bloom.scene.texture.height);
    BeginShaderMode(bloom.composite);
    SetShaderValueTexture(bloom.composite, bloom.glowLoc, bloom.blurB.texture);
    const Vector4 edge = ColorNormalize(grade.edge);
    SetShaderValue(bloom.composite, bloom.desaturateLoc, &grade.desaturate, SHADER_UNIFORM_FLOAT);
    SetShaderValue(bloom.composite, bloom.edgeLoc, &edge, SHADER_UNIFORM_VEC4);
    DrawTextureRec(bloom.scene.texture, {0, 0, width, -height}, {0, 0}, WHITE);
    EndShaderMode();
}

} // namespace ley
