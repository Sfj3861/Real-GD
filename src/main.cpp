#include <Geode/Geode.hpp>
#include <Geode/loader/GameEvent.hpp>
#include <Geode/loader/SettingV3.hpp>

using namespace geode::prelude;

$on_mod(Loaded) {
    log::info("RealDash loaded (Android / Geometry Dash 2.2091).");
}

$on_game(Loaded) {
    listenForKeybindSettingPresses(
        "toggle_key",
        [](Keybind const&, bool down, bool repeat, double) {
            if (!down || repeat) {
                return;
            }

            auto mod = Mod::get();
            auto enabled = mod->getSettingValue<bool>("graphics_enabled");
            mod->setSettingValue<bool>("graphics_enabled", !enabled);

            log::info("RealDash graphics processing: {}",
                !enabled ? "enabled" : "disabled");
        }
    );
}
