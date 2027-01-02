#include <Geode/Geode.hpp>
#include <Geode/loader/GameEvent.hpp>
#include <Geode/loader/SettingV3.hpp>

#include "graphics/GLCapabilities.hpp"
#include "graphics/RenderConfig.hpp"
#if defined(GEODE_IS_ANDROID)
#include "graphics/LiteRtNativeLoader.hpp"
#endif

using namespace geode::prelude;

$on_mod(Loaded) {
    log::info("RealDash loaded for Geometry Dash 2.2091.");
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
    // Startup-only native loader diagnostic. The inference API is deliberately
    // not enabled until the device confirms both libraries and the model load.
    (void) realdash::initializeLiteRtNativeRuntime();
#endif

    log::info("RealDash render loop will initialize on the first Cocos frame.");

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
