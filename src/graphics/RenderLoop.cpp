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
#include "RenderTuning.hpp"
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
    // Process-lifetime storage avoids running GL destructors after EGL shutdown.
    GLShaderProgram cinematic;
    GLShaderProgram neural;
    GLShaderProgram temporal;
    GLShaderProgram passthrough;
    GLRenderTarget sceneTarget;
    GLRenderTarget intermediateTarget;
    GLRenderTarget temporalTarget;
    GLRenderTarget historyTarget;
    GLFullscreenRenderer fullscreen;

    bool shadersAttempted = false;
    bool cinematicReady = false;
    bool neuralReady = false;
    bool temporalReady = false;
    bool historyValid = false;
    bool passthroughReady = false;

    bool hybridActive = false;
    GLShaderProgram* activeProgram = nullptr;
    FullscreenPassSettings cinematicPass;
    FullscreenPassSettings neuralPass;
    FullscreenPassSettings temporalPass;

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
    s.temporal.abandon();
    s.passthrough.abandon();
    s.sceneTarget.abandon();
    s.intermediateTarget.abandon();
    s.temporalTarget.abandon();
    s.historyTarget.abandon();

    s.cinematicReady = false;
    s.neuralReady = false;
    s.temporalReady = false;
    s.historyValid = false;
    s.passthroughReady = false;
    s.shadersAttempted = false;
    s.hybridActive = false;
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
    s.temporalReady = s.temporal.build(
        sources.fullscreenVertex, sources.temporalFragment
    );

    log::info(
        "RealDash render loop shaders: passthrough={} cinematic={} neural={} temporal={}",
        s.passthroughReady ? "ready" : "failed",
        s.cinematicReady ? "ready" : "failed",
        s.neuralReady ? "ready" : "failed",
        s.temporalReady ? "ready" : "failed"
    );
}

GLShaderProgram* selectProgram(RenderLoopState& s, RenderConfig const& config) {
    if (config.mode == RenderMode::Neural && s.neuralReady) {
        return &s.neural;
    }
    if (s.cinematicReady) return &s.cinematic;
    if (s.neuralReady) return &s.neural;
    if (s.passthroughReady) return &s.passthrough;
    return nullptr;
}

bool ensureTarget(
    GLRenderTarget& target,
    std::uint32_t width,
    std::uint32_t height,
    char const* label
) {
    if (target.valid() &&
        target.width() == width && target.height() == height) {
        return true;
    }

    // GLRenderTarget logs the first failed configuration and caches failed
    // dimensions, so do not emit another error on every subsequent frame.
    if (!target.create(width, height)) {
        return false;
    }

    log::info("RealDash {} target: {}x{}", label, width, height);
    return true;
}

void compositeAfterScene(RenderLoopState& s) {
    // drawScene() has returned. On Android the Cocos swapBuffers implementation
    // is a no-op; the platform presents the EGL surface after the frame callback.
    // Restore the framebuffer that was active before scene capture, then draw
    // the processed texture into that framebuffer.
    s.sceneTarget.unbind();

    if (!s.sceneTarget.valid()) {
        log::warn("RealDash scene target became invalid before composition.");
        return;
    }

    unsigned int inputTexture = s.sceneTarget.texture();
    if (s.temporalReady && s.passthroughReady) {
        const bool dimensionsChanged =
            !s.historyTarget.valid() ||
            s.historyTarget.width() != s.targetWidth ||
            s.historyTarget.height() != s.targetHeight;
        if (dimensionsChanged) s.historyValid = false;

        const bool temporalTargetsReady =
            ensureTarget(s.temporalTarget, s.targetWidth, s.targetHeight,
                "temporal output") &&
            ensureTarget(s.historyTarget, s.targetWidth, s.targetHeight,
                "temporal history");

        if (temporalTargetsReady && s.temporalTarget.bind()) {
            const bool analyzed = s.fullscreen.draw(
                s.temporal,
                s.sceneTarget.texture(),
                s.targetWidth,
                s.targetHeight,
                s.temporalPass,
                s.historyTarget.texture(),
                s.historyValid,
                s.temporalPass.neuralStrength
            );
            s.temporalTarget.unbind();

            if (analyzed && s.historyTarget.bind()) {
                const bool historyCopied = s.fullscreen.draw(
                    s.passthrough,
                    s.sceneTarget.texture(),
                    s.targetWidth,
                    s.targetHeight
                );
                s.historyTarget.unbind();
                if (historyCopied) {
                    s.historyValid = true;
                    inputTexture = s.temporalTarget.texture();
                } else {
                    s.historyValid = false;
                }
            } else {
                s.historyValid = false;
            }
        }
    }

    if (s.hybridActive) {
        const bool intermediateReady =
            ensureTarget(s.intermediateTarget, s.targetWidth, s.targetHeight,
                "hybrid intermediate");

        if (intermediateReady && s.intermediateTarget.bind()) {
            const bool cinematicDone = s.fullscreen.draw(
                s.cinematic,
                inputTexture,
                s.targetWidth,
                s.targetHeight,
                s.cinematicPass
            );

            s.intermediateTarget.unbind();

            if (cinematicDone) {
                const bool neuralDone = s.fullscreen.draw(
                    s.neural,
                    s.intermediateTarget.texture(),
                    s.targetWidth,
                    s.targetHeight,
                    s.neuralPass
                );
                if (neuralDone) return;
            }
        }

        log::warn("RealDash hybrid chain failed; trying a single-pass fallback.");
    }

    if (s.activeProgram) {
        const auto& pass = s.activeProgram == &s.neural
            ? s.neuralPass
            : s.cinematicPass;

        if (s.fullscreen.draw(
                *s.activeProgram,
                inputTexture,
                s.targetWidth,
                s.targetHeight,
                pass)) {
            return;
        }
    }

    if (s.passthroughReady &&
        s.fullscreen.draw(
            s.passthrough,
            inputTexture,
            s.targetWidth,
            s.targetHeight)) {
        return;
    }

    log::warn("RealDash could not composite the captured scene.");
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

        if ((renderState.cinematicReady &&
                !renderState.cinematic.isUsable()) ||
            (renderState.neuralReady &&
                !renderState.neural.isUsable()) ||
            (renderState.temporalReady &&
                !renderState.temporal.isUsable()) ||
            (renderState.passthroughReady &&
                !renderState.passthrough.isUsable()) ||
            (renderState.sceneTarget.valid() &&
                !renderState.sceneTarget.isUsable()) ||
            (renderState.intermediateTarget.valid() &&
                !renderState.intermediateTarget.isUsable()) ||
            (renderState.temporalTarget.valid() &&
                !renderState.temporalTarget.isUsable()) ||
            (renderState.historyTarget.valid() &&
                !renderState.historyTarget.isUsable())) {
            realdash::abandonGLObjects(renderState);
        }

        realdash::initializeShaders(renderState);
        auto* program = realdash::selectProgram(renderState, config);
        if (!program) {
            return CCDirector::drawScene();
        }

        const auto tuning = realdash::makeRenderTuning(config);

        GLint viewport[4] = {0, 0, 0, 0};
        glGetIntegerv(GL_VIEWPORT, viewport);
        if (viewport[2] <= 0 || viewport[3] <= 0) {
            return CCDirector::drawScene();
        }

        const auto scale = std::clamp(tuning.renderScale, 0.5f, 1.25f);
        const auto width = static_cast<std::uint32_t>(
            std::max(1.0f, static_cast<float>(viewport[2]) * scale)
        );
        const auto height = static_cast<std::uint32_t>(
            std::max(1.0f, static_cast<float>(viewport[3]) * scale)
        );

        if (!realdash::ensureTarget(
                renderState.sceneTarget, width, height, "scene capture") ||
            !renderState.sceneTarget.bind()) {
            return CCDirector::drawScene();
        }

        renderState.targetWidth = width;
        renderState.targetHeight = height;
        renderState.activeProgram = program;
        renderState.hybridActive =
            config.mode == realdash::RenderMode::Hybrid &&
            tuning.useNeuralPass &&
            renderState.cinematicReady &&
            renderState.neuralReady;

        renderState.cinematicPass.enabled = true;
        renderState.cinematicPass.bloomStrength =
            tuning.useBloom ? tuning.bloomStrength : 0.0f;
        renderState.cinematicPass.contrast = tuning.contrast;
        renderState.cinematicPass.saturation = tuning.saturation;

        renderState.neuralPass.enabled = true;
        renderState.neuralPass.neuralStrength = tuning.detailStrength;
        renderState.temporalPass.neuralStrength = 0.28f;

        // Capture the complete Cocos scene into the off-screen framebuffer.
        CCDirector::drawScene();

        // Compose only after the original drawScene has returned. This avoids
        // depending on a CCEGLView::swapBuffers hook for Android presentation.
        realdash::compositeAfterScene(renderState);

        renderState.sceneTarget.unbind();
        renderState.intermediateTarget.unbind();
        renderState.temporalTarget.unbind();
        renderState.historyTarget.unbind();
        renderState.hybridActive = false;
        renderState.activeProgram = nullptr;
    }
};
#endif
