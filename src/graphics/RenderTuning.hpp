#pragma once

#include "RenderConfig.hpp"

namespace realdash {

struct RenderTuning {
    float renderScale = 1.0f;
    float bloomStrength = 0.25f;
    float contrast = 1.05f;
    float saturation = 1.0f;
    float detailStrength = 0.0f;
    bool useBloom = false;
    bool useAmbientOcclusion = false;
    bool useShadows = false;
    bool useReflections = false;
    bool useVolumetrics = false;
    bool useNeuralPass = false;
};

// Converts user settings into bounded values consumed by the render pipeline.
RenderTuning makeRenderTuning(RenderConfig const& config);

} // namespace realdash
