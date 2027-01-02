#pragma once

#include <string>

namespace realdash {

enum class RenderScope {
    Original,
    Gameplay,
    Full
};

enum class RenderMode {
    Cinematic,
    Neural,
    Hybrid
};

enum class QualityPreset {
    Low,
    Medium,
    High,
    Ultra,
    Custom
};

struct RenderConfig {
    bool enabled = true;
    bool floatingButton = false;
    RenderScope scope = RenderScope::Full;
    RenderMode mode = RenderMode::Hybrid;
    QualityPreset quality = QualityPreset::Medium;
    float renderScale = 1.0f;

    bool bloom = true;
    bool ambientOcclusion = false;
    bool dynamicShadows = false;
    bool reflections = false;
    bool volumetricLighting = false;
    bool neuralEnhancement = false;

    static RenderConfig fromGeodeSettings();
};

const char* toString(RenderScope scope);
const char* toString(RenderMode mode);
const char* toString(QualityPreset quality);

} // namespace realdash
