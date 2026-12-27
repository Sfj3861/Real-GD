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

    return true;
}

bool loadShaderSources(ShaderSources& sources) {
    auto shaderDirectory = Mod::get()->getResourcesDir() / "shaders";

    return
        readShader(shaderDirectory / "fullscreen.vert",
            sources.fullscreenVertex, "fullscreen vertex") &&
        readShader(shaderDirectory / "cinematic.frag",
            sources.cinematicFragment, "cinematic fragment") &&
        readShader(shaderDirectory / "neural_approx.frag",
            sources.neuralFragment, "neural fragment");
}

} // namespace realdash
