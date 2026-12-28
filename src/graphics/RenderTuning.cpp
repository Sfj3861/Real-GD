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

    // Cinematic grading is intentionally visible at every preset. Lower
    // presets reduce expensive resolution before weakening the actual look.
    if (config.mode == RenderMode::Cinematic || config.mode == RenderMode::Hybrid) {
        switch (config.quality) {
            case QualityPreset::Low:
                tuning.bloomStrength = 0.18f;
                tuning.contrast = 1.10f;
                tuning.saturation = 1.06f;
                break;
            case QualityPreset::Medium:
                tuning.bloomStrength = 0.32f;
                tuning.contrast = 1.16f;
                tuning.saturation = 1.10f;
                break;
            case QualityPreset::High:
                tuning.bloomStrength = 0.42f;
                tuning.contrast = 1.20f;
                tuning.saturation = 1.13f;
                break;
            case QualityPreset::Ultra:
            case QualityPreset::Custom:
                tuning.bloomStrength = 0.52f;
                tuning.contrast = 1.24f;
                tuning.saturation = 1.16f;
                break;
        }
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
