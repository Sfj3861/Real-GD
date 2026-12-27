#include <Geode/Geode.hpp>

#if defined(GEODE_IS_ANDROID)
#include <Geode/modify/CCDirector.hpp>
#include <GLES2/gl2.h>

#include <algorithm>
#include <cstdint>

#include "GLFullscreenRenderer.hpp"
#include "GLRenderTarget.hpp"
#include "GLShaderProgram.hpp"
#include "RenderConfig.hpp"
#include "ShaderResources.hpp"

using namespace geode::prelude;

namespace realdash {
namespace {

struct RenderLoopState {
    // Intentionally process-lifetime: GL objects must not be deleted after the
    // Android EGL context has already been destroyed during application exit.
    GLShaderProgram cinematic;
    GLShaderProgram neural;
    GLRenderTarget sceneTarget;
    GLFullscreenRenderer fullscreen;
    bool shadersAttempted = false;
    bool cinematicReady = false;
    bool neuralReady = false;
    std::uint32_t targetWidth = 0;
    std::uint32_t targetHeight = 0;
};

RenderLoopState& state() {
    static auto* instance = new RenderLoopState();
    return *instance;
}

void abandonGLObjects(RenderLoopState& s) {
    s.cinematic.abandon();
    s.neural.abandon();
    s.sceneTarget.abandon();
    s.cinematicReady = false;
    s.neuralReady = false;
    s.shadersAttempted = false;
    s.targetWidth = 0;
    s.targetHeight = 0;
}

void initializeShaders(RenderLoopState& s) {
    if (s.shadersAttempted) return;
    s.shadersAttempted = true;

    ShaderSources sources;
    if (!loadShaderSources(sources)) {
        log::error("RealDash render loop: shader resources unavailable; using original rendering.");
        return;
    }

    s.cinematicReady = s.cinematic.build(
        sources.fullscreenVertex, sources.cinematicFragment
    );
    s.neuralReady = s.neural.build(
        sources.fullscreenVertex, sources.neuralFragment
    );

    log::info("RealDash render loop shaders: cinematic={} neural={}",
        s.cinematicReady ? "ready" : "failed",
        s.neuralReady ? "ready" : "failed");
}

GLShaderProgram* selectProgram(RenderLoopState& s, RenderConfig const& config) {
    const bool useNeural =
        config.mode == RenderMode::Neural ||
        (config.mode == RenderMode::Hybrid && config.neuralEnhancement);

    if (useNeural && s.neuralReady) return &s.neural;
    if (s.cinematicReady) return &s.cinematic;
    if (s.neuralReady) return &s.neural;
    return nullptr;
}

bool ensureTarget(RenderLoopState& s, std::uint32_t width, std::uint32_t height) {
    if (s.sceneTarget.valid() &&
        s.targetWidth == width && s.targetHeight == height) {
        return true;
    }

    if (!s.sceneTarget.create(width, height)) {
        s.targetWidth = 0;
        s.targetHeight = 0;
        return false;
    }

    s.targetWidth = width;
    s.targetHeight = height;
    log::info("RealDash scene capture target: {}x{}", width, height);
    return true;
}

} // namespace
} // namespace realdash

class $modify(RealDashCCDirector, CCDirector) {
    void drawScene() {
        auto config = realdash::RenderConfig::fromGeodeSettings();
        if (!config.enabled) {
            return CCDirector::drawScene();
        }

        auto& renderState = realdash::state();

        // EGL may recreate the context after the app is backgrounded. Detect
        // invalid object names before using them and rebuild in the new context.
        if ((renderState.cinematicReady &&
                !renderState.cinematic.isUsable()) ||
            (renderState.neuralReady &&
                !renderState.neural.isUsable()) ||
            (renderState.sceneTarget.valid() &&
                !renderState.sceneTarget.isUsable())) {
            realdash::abandonGLObjects(renderState);
        }

        realdash::initializeShaders(renderState);
        auto* program = realdash::selectProgram(renderState, config);
        if (!program) {
            return CCDirector::drawScene();
        }

        GLint viewport[4] = {0, 0, 0, 0};
        glGetIntegerv(GL_VIEWPORT, viewport);
        if (viewport[2] <= 0 || viewport[3] <= 0) {
            return CCDirector::drawScene();
        }

        const auto scale = std::clamp(config.renderScale, 0.5f, 1.25f);
        const auto width = static_cast<std::uint32_t>(
            std::max(1.0f, static_cast<float>(viewport[2]) * scale)
        );
        const auto height = static_cast<std::uint32_t>(
            std::max(1.0f, static_cast<float>(viewport[3]) * scale)
        );

        if (!realdash::ensureTarget(renderState, width, height) ||
            !renderState.sceneTarget.bind()) {
            return CCDirector::drawScene();
        }

        // The original Cocos scene is rendered into the off-screen target.
        // drawScene returns before the Android display-link swaps the buffers.
        CCDirector::drawScene();

        renderState.sceneTarget.unbind();

        realdash::FullscreenPassSettings pass;
        pass.enabled = true;
        pass.bloomStrength = config.bloom ? 0.35f : 0.0f;
        pass.contrast = 1.08f;
        pass.saturation = 1.08f;
        pass.neuralStrength = 0.35f;

        if (!renderState.fullscreen.draw(
                *program,
                renderState.sceneTarget.texture(),
                width,
                height,
                pass)) {
            log::warn("RealDash full-screen composite failed for this frame.");
        }
    }
};
#endif
