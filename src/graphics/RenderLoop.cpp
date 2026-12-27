#include <Geode/Geode.hpp>

#if defined(GEODE_IS_ANDROID)
#include <Geode/modify/CCDirector.hpp>
#include <GLES2/gl2.h>

#include <algorithm>
#include <cstdint>
#include <string>

#include "GLFullscreenRenderer.hpp"
#include "GLRenderTarget.hpp"
#include "GLShaderProgram.hpp"
#include "RenderConfig.hpp"
#include "ShaderResources.hpp"

using namespace geode::prelude;

namespace realdash {
namespace {

constexpr char const* FALLBACK_VERTEX =
    "#version 100\n"
    "attribute vec2 a_position;\n"
    "attribute vec2 a_texCoord;\n"
    "varying vec2 v_texCoord;\n"
    "void main(){ v_texCoord=a_texCoord; gl_Position=vec4(a_position,0.0,1.0); }\n";

constexpr char const* FALLBACK_FRAGMENT =
    "#version 100\n"
    "precision mediump float;\n"
    "varying vec2 v_texCoord;\n"
    "uniform sampler2D u_texture;\n"
    "void main(){ gl_FragColor=texture2D(u_texture,v_texCoord); }\n";

struct RenderLoopState {
    // Intentionally process-lifetime: GL objects must not be deleted after the
    // Android EGL context has already been destroyed during application exit.
    GLShaderProgram cinematic;
    GLShaderProgram neural;
    GLShaderProgram passthrough;
    GLRenderTarget sceneTarget;
    GLFullscreenRenderer fullscreen;

    bool shadersAttempted = false;
    bool cinematicReady = false;
    bool neuralReady = false;
    bool passthroughReady = false;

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
    s.passthrough.abandon();
    s.sceneTarget.abandon();

    s.cinematicReady = false;
    s.neuralReady = false;
    s.passthroughReady = false;
    s.shadersAttempted = false;
    s.targetWidth = 0;
    s.targetHeight = 0;
}

void initializeShaders(RenderLoopState& s) {
    if (s.shadersAttempted) return;
    s.shadersAttempted = true;

    ShaderSources sources;
    const bool resourcesLoaded = loadShaderSources(sources);
    const std::string vertexSource = resourcesLoaded
        ? sources.fullscreenVertex
        : FALLBACK_VERTEX;

    // Always create a neutral pass-through program first. If an effect shader
    // fails, the captured scene can still be presented without visual changes.
    s.passthroughReady = s.passthrough.build(
        vertexSource, FALLBACK_FRAGMENT
    );

    if (!resourcesLoaded) {
        log::error("RealDash effect shaders unavailable; pass-through fallback {}.",
            s.passthroughReady ? "ready" : "failed");
        return;
    }

    s.cinematicReady = s.cinematic.build(
        sources.fullscreenVertex, sources.cinematicFragment
    );
    s.neuralReady = s.neural.build(
        sources.fullscreenVertex, sources.neuralFragment
    );

    log::info(
        "RealDash render loop shaders: passthrough={} cinematic={} neural={}",
        s.passthroughReady ? "ready" : "failed",
        s.cinematicReady ? "ready" : "failed",
        s.neuralReady ? "ready" : "failed"
    );
}

GLShaderProgram* selectProgram(RenderLoopState& s, RenderConfig const& config) {
    const bool useNeural =
        config.mode == RenderMode::Neural ||
        (config.mode == RenderMode::Hybrid && config.neuralEnhancement);

    if (useNeural && s.neuralReady) return &s.neural;
    if (!useNeural && s.cinematicReady) return &s.cinematic;
    if (s.cinematicReady) return &s.cinematic;
    if (s.neuralReady) return &s.neural;
    if (s.passthroughReady) return &s.passthrough;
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
            (renderState.passthroughReady &&
                !renderState.passthrough.isUsable()) ||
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

        // Capture the complete Cocos scene into the off-screen color texture.
        // The display-link swaps buffers only after drawScene has returned.
        CCDirector::drawScene();

        renderState.sceneTarget.unbind();

        realdash::FullscreenPassSettings pass;
        pass.enabled = true;
        pass.bloomStrength = config.bloom ? 0.35f : 0.0f;
        pass.contrast = 1.08f;
        pass.saturation = 1.08f;
        pass.neuralStrength = 0.35f;

        bool composited = renderState.fullscreen.draw(
            *program, renderState.sceneTarget.texture(), width, height, pass
        );

        // If the selected effect pass cannot be drawn, try presenting the
        // captured image unchanged instead of leaving the display buffer blank.
        if (!composited && program != &renderState.passthrough &&
            renderState.passthroughReady) {
            composited = renderState.fullscreen.draw(
                renderState.passthrough,
                renderState.sceneTarget.texture(),
                width,
                height
            );
        }

        if (!composited) {
            log::warn("RealDash composite failed; the captured frame was not presented.");
        }
    }
};
#endif
