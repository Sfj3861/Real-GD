#include "ShaderResources.hpp"

#include <Geode/Geode.hpp>
#include <Geode/utils/file.hpp>

#include <utility>

using namespace geode::prelude;

namespace realdash {

static bool readShader(
    asp::fs::PathView path,
    std::string& destination,
    char const* label
) {
    auto result = file::readString(path);
    if (!result) {
        log::error("RealDash could not read {} shader resource: {}",
            label, result.unwrapErr());
        return false;
    }

    destination = std::move(result).unwrap();
    if (destination.empty()) {
        log::error("RealDash shader resource '{}' is empty.", label);
        return false;
    }

    log::info("RealDash loaded {} shader ({} bytes).", label, destination.size());
    return true;
}

bool loadShaderSources(ShaderSources& sources) {
    // Geode packages files matched by "resources/shaders/*" directly in
    // this mod's resource directory, without preserving the shaders folder.
    // Looking under an extra /shaders component forced the pass-through path.
    auto resourceDirectory = Mod::get()->getResourcesDir();

    return
        readShader(resourceDirectory / "fullscreen.vert",
            sources.fullscreenVertex, "fullscreen vertex") &&
        readShader(resourceDirectory / "cinematic.frag",
            sources.cinematicFragment, "cinematic fragment") &&
        readShader(resourceDirectory / "neural_approx.frag",
            sources.neuralFragment, "neural fragment") &&
        readShader(resourceDirectory / "temporal.frag",
            sources.temporalFragment, "temporal analysis fragment");
}

} // namespace realdash
