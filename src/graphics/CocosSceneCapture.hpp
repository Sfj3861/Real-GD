#pragma once

#include "SceneExtractor.hpp"
#include <cstdint>

namespace cocos2d { class CCSprite; class CCParticleSystemQuad; }

namespace realdash {

// Diagnostic-only bridge. It copies resolved Cocos draw data into a frame
// snapshot and never retains Cocos pointers or changes the original draw.
class CocosSceneCapture {
public:
    static CocosSceneCapture& get();

    void begin(std::uint32_t width, std::uint32_t height);
    void captureSprite(cocos2d::CCSprite* sprite);
    void noteParticleSystem(cocos2d::CCParticleSystemQuad* system);
    void end();

    std::uint64_t capturedSprites() const;
    std::uint64_t observedParticleSystems() const;
    std::uint64_t rejectedSprites() const;

private:
    CocosSceneCapture() = default;
    SceneExtractor m_extractor;
    std::uint64_t m_sprites = 0;
    std::uint64_t m_particles = 0;
    std::uint64_t m_rejected = 0;
    bool m_active = false;
};

} // namespace realdash
