#include <Geode/Geode.hpp>

#if defined(GEODE_IS_ANDROID)
#include <Geode/modify/CCDirector.hpp>
#include <Geode/modify/CCEGLView.hpp>
#include <GLES2/gl2.h>

#include <algorithm>
#include <cstdint>
#include <string>

#include "GLFullscreenRenderer.hpp"
#include "GLRenderTarget.hpp"
#include "GLShaderProgram.hpp"
#include "RenderConfig.hpp"
#include "CocosSceneCapture.hpp"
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
    GLShaderProgram cinematic;
    GLShaderProgram neural;
    GLShaderProgram passthrough;
    GLRenderTarget sceneTarget;
    GLFullscreenRenderer fullscreen;

    bool shadersAttempted = false;
    bool cinematicReady = false;
    bool neuralReady = false;
    bool passthroughReady = false;

    bool captureActive = false;
    bool compositeAttempted = false;
    GLShaderProgram* activeProgram = nullptr;
    FullscreenPassSettings activePass;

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
    s.captureActive = false;
    s.compositeAttempted = false;
    s.activeProgram = nullptr;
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

void compositeBeforeSwap(RenderLoopState& s) {
    if (!s.captureActive || s.compositeAttempted) return;
    s.compositeAttempted = true;

    // Cocos has finished drawing into the off-screen target. Restore the
    // window framebuffer and viewport before presenting the processed image.
    s.sceneTarget.unbind();

    bool composited = false;
    if (s.activeProgram && s.sceneTarget.valid()) {
        composited = s.fullscreen.draw(
            *s.activeProgram,
            s.sceneTarget.texture(),
            s.targetWidth,
            s.targetHeight,
            s.activePass
        );

        // If the selected effect shader fails, try a pass-through composite
        // so the captured game frame is still presented.
        if (!composited && s.activeProgram != &s.passthrough &&
            s.passthroughReady) {
            composited = s.fullscreen.draw(
                s.passthrough,
                s.sceneTarget.texture(),
                s.targetWidth,
                s.targetHeight
            );
        }
    }

    if (!composited) {
        log::warn("RealDash composite failed before buffer swap.");
    }

    // The selection is session-stable, but each frame gets a fresh capture.
    s.captureActive = false;
    s.compositeAttempted = false;
    s.activeProgram = nullptr;
}

} // namespace
} // namespace realdash

class $modify(RealDashCCDirector, CCDirector) {
    void drawScene() {
        auto config = realdash::RenderConfig::fromGeodeSettings();

        // Original mode deliberately bypasses RealDash.
        // Gameplay-only isolation is not implemented yet; fail closed rather
        // than accidentally post-process menus and editor screens.
        if (!config.enabled ||
            config.scope == realdash::RenderScope::Original ||
            config.scope == realdash::RenderScope::Gameplay) {
            GLint captureViewport[4] = {0, 0, 0, 0};
            glGetIntegerv(GL_VIEWPORT, captureViewport);
            if (captureViewport[2] > 0 && captureViewport[3] > 0) {
                realdash::CocosSceneCapture::get().begin(
                    static_cast<std::uint32_t>(captureViewport[2]),
                    static_cast<std::uint32_t>(captureViewport[3])
                );
            }
            CCDirector::drawScene();
            realdash::CocosSceneCapture::get().end();
            return;
        }

        auto& renderState = realdash::state();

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
        if (!program) return CCDirector::drawScene();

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

        renderState.activeProgram = program;
        renderState.activePass.enabled = true;
        renderState.activePass.bloomStrength = config.bloom ? 0.35f : 0.0f;
        renderState.activePass.contrast = 1.08f;
        renderState.activePass.saturation = 1.08f;
        renderState.activePass.neuralStrength = 0.35f;
        renderState.captureActive = true;
        renderState.compositeAttempted = false;

        // Capture is diagnostic only. Cocos remains the sole presenter;
        // RealDash does not consume this snapshot for rendering yet.
        realdash::CocosSceneCapture::get().begin(width, height);
        CCDirector::drawScene();
        realdash::CocosSceneCapture::get().end();

        // Keep the off-screen target bound until swapBuffers(). The swap hook
        // restores the window framebuffer, composites the captured frame,
        // and then lets EGL present it.

    }
};

class $modify(RealDashCCEGLView, CCEGLView) {
    void swapBuffers() {
        auto& renderState = realdash::state();
        realdash::compositeBeforeSwap(renderState);
        CCEGLView::swapBuffers();
    }
};
#endif
