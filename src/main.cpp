#include <Geode/Geode.hpp>
#include <Geode/loader/GameEvent.hpp>
#include <Geode/loader/SettingV3.hpp>

#include "graphics/GLCapabilities.hpp"
#include "graphics/GLShaderProgram.hpp"
#include "graphics/RenderConfig.hpp"
#include "graphics/ShaderResources.hpp"

using namespace geode::prelude;

$on_mod(Loaded) {
    log::info("RealDash v{} loaded for Geometry Dash 2.2091.",
        Mod::get()->getVersion().toString());
}

$on_game(Loaded) {
    auto config = realdash::RenderConfig::fromGeodeSettings();
    auto capabilities = realdash::GLCapabilities::detect();

    log::info("RealDash mode: {} | quality: {} | enabled: {}",
        realdash::toString(config.mode),
        realdash::toString(config.quality),
        config.enabled ? "yes" : "no");

    log::info("RealDash graphics capabilities: {}", capabilities.summary());

#if defined(GEODE_IS_ANDROID)
    if (config.enabled) {
        realdash::ShaderSources sources;
        if (realdash::loadShaderSources(sources)) {
            // Compile probes verify that the packaged GLSL is accepted by the
            // active GLES context. They are intentionally not retained or
            // drawn: framebuffer integration is a separate implementation step.
            realdash::GLShaderProgram cinematicProbe;
            realdash::GLShaderProgram neuralProbe;

            const bool cinematicReady = cinematicProbe.build(
                sources.fullscreenVertex, sources.cinematicFragment
            );
            const bool neuralReady = neuralProbe.build(
                sources.fullscreenVertex, sources.neuralFragment
            );

            log::info("RealDash shader validation: cinematic={} neural={}",
                cinematicReady ? "ready" : "failed",
                neuralReady ? "ready" : "failed");
        }
        else {
            log::error("RealDash shader resources could not be loaded.");
        }
    }
#endif

    listenForKeybindSettingPresses(
        "toggle_key",
        [](Keybind const&, bool down, bool repeat, double) {
            if (!down || repeat) return;

            auto mod = Mod::get();
            auto enabled = mod->getSettingValue<bool>("graphics_enabled");
            mod->setSettingValue<bool>("graphics_enabled", !enabled);

            log::info("RealDash master switch: {}",
                !enabled ? "enabled" : "disabled");
        }
    );
}
