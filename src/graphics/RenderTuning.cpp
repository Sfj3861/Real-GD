#include "RenderTuning.hpp"
#include <algorithm>

namespace realdash {

RenderTuning makeRenderTuning(RenderConfig const& config) {
    RenderTuning tuning;

    float qualityScale = 1.0f;
    switch (config.quality) {
        case QualityPreset::Low: qualityScale = 0.60f; break;
        case QualityPreset::Medium: qualityScale = 0.75f; break;
        case QualityPreset::High: qualityScale = 0.90f; break;
        case QualityPreset::Ultra: qualityScale = 1.00f; break;
        case QualityPreset::Custom: qualityScale = config.renderScale; break;
    }

    tuning.renderScale = std::clamp(
        std::min(qualityScale, config.renderScale), 0.5f, 1.25f
    );

    tuning.useBloom = config.enabled && config.bloom;
    tuning.useAmbientOcclusion = config.enabled && config.ambientOcclusion;
    tuning.useShadows = config.enabled && config.dynamicShadows;
    tuning.useReflections = config.enabled && config.reflections;
    tuning.useVolumetrics = config.enabled && config.volumetricLighting;

    // Neural mode always selects the neural shader. In Hybrid mode the neural
    // pass is added only when the user explicitly enables neural enhancement.
    tuning.useNeuralPass = config.enabled &&
        (config.mode == RenderMode::Neural ||
         (config.mode == RenderMode::Hybrid && config.neuralEnhancement));

    if (config.mode == RenderMode::Cinematic || config.mode == RenderMode::Hybrid) {
        tuning.bloomStrength =
            config.quality == QualityPreset::Low ? 0.12f : 0.28f;
        tuning.contrast = 1.08f;
        tuning.saturation = 1.04f;
    }

    if (tuning.useNeuralPass) {
        tuning.detailStrength =
            config.quality == QualityPreset::Ultra ? 0.32f : 0.18f;
    }

    if (config.quality == QualityPreset::Low) {
        tuning.useAmbientOcclusion = false;
        tuning.useShadows = false;
        tuning.useReflections = false;
        tuning.useVolumetrics = false;
    }

    return tuning;
}

} // namespace realdash
