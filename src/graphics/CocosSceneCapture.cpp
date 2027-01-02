#include "CocosSceneCapture.hpp"

#if defined(GEODE_IS_ANDROID)
#include <Geode/Geode.hpp>
#include <Geode/modify/CCSprite.hpp>
#include <Geode/modify/CCParticleSystemQuad.hpp>
#include <Geode/cocos/sprite_nodes/CCSprite.h>
#include <Geode/cocos/particle_nodes/CCParticleSystemQuad.h>
#include <Geode/cocos/cocoa/CCAffineTransform.h>

#include <algorithm>
#include <cmath>

using namespace cocos2d;

namespace realdash {

CocosSceneCapture& CocosSceneCapture::get() {
    static auto* instance = new CocosSceneCapture();
    return *instance;
}

void CocosSceneCapture::begin(std::uint32_t width, std::uint32_t height) {
    m_extractor.begin(width, height);
    m_sprites = 0;
    m_particles = 0;
    m_rejected = 0;
    m_active = width != 0 && height != 0;
}

void CocosSceneCapture::captureSprite(CCSprite* sprite) {
    if (!m_active || !sprite || !sprite->isVisible()) return;

    auto* texture = sprite->getTexture();
    if (!texture || texture->getName() == 0) {
        ++m_rejected;
        return;
    }

    const auto quad = sprite->getQuad();
    const auto transform = sprite->nodeToWorldTransform();
    const ccV3F_C4B_T2F* source[4] = {
        &quad.bl, &quad.br, &quad.tl, &quad.tr
    };
    float positions[8]{};
    float uvs[8]{};

    for (int i = 0; i < 4; ++i) {
        const float x = source[i]->vertices.x;
        const float y = source[i]->vertices.y;
        positions[i * 2] = transform.a * x + transform.c * y + transform.tx;
        positions[i * 2 + 1] = transform.b * x + transform.d * y + transform.ty;
        uvs[i * 2] = source[i]->texCoords.u;
        uvs[i * 2 + 1] = source[i]->texCoords.v;
    }

    const auto color = sprite->getDisplayedColor();
    const float opacity = static_cast<float>(sprite->getDisplayedOpacity()) / 255.0f;
    const bool submitted = m_extractor.submitSprite(
        texture->getName(), sprite->getZOrder(), positions, uvs,
        static_cast<float>(color.r) / 255.0f,
        static_cast<float>(color.g) / 255.0f,
        static_cast<float>(color.b) / 255.0f,
        opacity
    );

    if (submitted) ++m_sprites;
    else ++m_rejected;
}

void CocosSceneCapture::noteParticleSystem(CCParticleSystemQuad* system) {
    if (m_active && system && system->isVisible()) ++m_particles;
}

void CocosSceneCapture::end() {
    if (!m_active) return;
    m_extractor.finish();
    m_active = false;
}

std::uint64_t CocosSceneCapture::capturedSprites() const { return m_sprites; }
std::uint64_t CocosSceneCapture::observedParticleSystems() const { return m_particles; }
std::uint64_t CocosSceneCapture::rejectedSprites() const { return m_rejected; }

} // namespace realdash

class $modify(RealDashCaptureSprite, cocos2d::CCSprite) {
    void draw() {
        realdash::CocosSceneCapture::get().captureSprite(this);
        cocos2d::CCSprite::draw();
    }
};

class $modify(RealDashCaptureParticles, cocos2d::CCParticleSystemQuad) {
    void draw() {
        realdash::CocosSceneCapture::get().noteParticleSystem(this);
        cocos2d::CCParticleSystemQuad::draw();
    }
};
#endif
