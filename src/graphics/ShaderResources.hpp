#pragma once

#include <string>

namespace realdash {

struct ShaderSources {
    std::string fullscreenVertex;
    std::string cinematicFragment;
    std::string neuralFragment;
    std::string temporalFragment;
};

// Reads packaged shader files from this mod's Geode resources directory.
// This function performs file I/O only; call it outside performance-critical
// render callbacks.
bool loadShaderSources(ShaderSources& sources);

} // namespace realdash
