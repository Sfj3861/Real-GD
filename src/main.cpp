#include <Geode/Geode.hpp>

using namespace geode::prelude;

$on_mod(Loaded) {
    log::info("RealDash {} loaded for Geometry Dash 2.2091 / Geode 6.1.0.",
        Mod::get()->getVersion().toString());

    // The first milestone intentionally keeps the game renderer untouched.
    // Rendering hooks will be added only after the Android render pipeline
    // and device capabilities have been validated.
}
