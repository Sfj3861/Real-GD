#pragma once
#include "SceneRenderTypes.hpp"
#include <cstdint>

namespace realdash {

// Renderer-neutral scene collection API. The Cocos adapter submits the
// currently resolved sprite state; no Cocos object is retained across frames.
class SceneExtractor {
public:
    void begin(std::uint32_t width, std::uint32_t height);
    bool submitSprite(std::uint32_t texture, std::int32_t layer,
        float const positions[8], float const uvs[8],
        float r, float g, float b, float a);
    bool submitAnimatedSprite(std::uint32_t layer, float const positions[8],
        float const* frameUVs, std::uint32_t const* frameTextures,
        float const* frameDurations, std::uint32_t frameCount,
        double elapsedSeconds, bool loop,
        float r, float g, float b, float a);
    SceneSnapshot finish();
    SceneSnapshot const& snapshot() const { return m_snapshot; }

private:
    SceneSnapshot m_snapshot;
    std::uint64_t m_sequence = 0;
    bool m_collecting = false;
};

} // namespace realdash
