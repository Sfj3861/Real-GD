#pragma once

#include <string>

namespace realdash {

struct GLCapabilities {
    std::string vendor;
    std::string renderer;
    std::string version;
    std::string shadingLanguage;
    bool contextAvailable = false;
    bool supportsES3 = false;
    bool supportsNPOT = false;
    bool supportsFloatTextures = false;

    static GLCapabilities detect();
    std::string summary() const;
};

} // namespace realdash
