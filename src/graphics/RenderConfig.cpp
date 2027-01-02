#include "RenderConfig.hpp"
#include <Geode/Geode.hpp>
#include <algorithm>
#include <string>

using namespace geode::prelude;

namespace realdash {

static std::string getStringSetting(char const* key, std::string fallback) {
    auto value = Mod::get()->getSettingValue<std::string>(key);
    return value.empty() ? fallback : value;
}

RenderConfig RenderConfig::fromGeodeSettings() {
    auto mod = Mod::get();
    RenderConfig config;

    config.enabled = mod->getSettingValue<bool>("graphics_enabled");
    config.floatingButton = mod->getSettingValue<bool>("floating_button");
    config.renderScale = std::clamp(
        static_cast<float>(mod->getSettingValue<double>("render_scale")), 0.5f, 1.25f
    );

    const auto scopeValue = getStringSetting("render_scope", "full");
    if (scopeValue == "original") config.scope = RenderScope::Original;
    else if (scopeValue == "gameplay") config.scope = RenderScope::Gameplay;
    else config.scope = RenderScope::Full;

    const auto modeValue = getStringSetting("render_mode", "hybrid");
    if (modeValue == "cinematic") config.mode = RenderMode::Cinematic;
    else if (modeValue == "neural") config.mode = RenderMode::Neural;
    else config.mode = RenderMode::Hybrid;

    const auto qualityValue = getStringSetting("quality", "medium");
    if (qualityValue == "low") config.quality = QualityPreset::Low;
    else if (qualityValue == "high") config.quality = QualityPreset::High;
    else if (qualityValue == "ultra") config.quality = QualityPreset::Ultra;
    else if (qualityValue == "custom") config.quality = QualityPreset::Custom;
    else config.quality = QualityPreset::Medium;

    config.bloom = mod->getSettingValue<bool>("effect_bloom");
    config.ambientOcclusion = mod->getSettingValue<bool>("effect_ao");
    config.dynamicShadows = mod->getSettingValue<bool>("effect_shadows");
    config.reflections = mod->getSettingValue<bool>("effect_reflections");
    config.volumetricLighting = mod->getSettingValue<bool>("effect_volumetrics");
    config.neuralEnhancement = mod->getSettingValue<bool>("effect_neural");

    return config;
}

const char* toString(RenderScope scope) {
    switch (scope) {
        case RenderScope::Original: return "Original Renderer";
        case RenderScope::Gameplay: return "Gameplay Renderer (not yet available)";
        case RenderScope::Full: return "Full Renderer";
    }
    return "Unknown";
}

const char* toString(RenderMode mode) {
    switch (mode) {
        case RenderMode::Cinematic: return "Cinematic Realism";
        case RenderMode::Neural: return "Neural Visual Enhancement";
        case RenderMode::Hybrid: return "Hybrid Rendering";
    }
    return "Unknown";
}

const char* toString(QualityPreset quality) {
    switch (quality) {
        case QualityPreset::Low: return "Low";
        case QualityPreset::Medium: return "Medium";
        case QualityPreset::High: return "High";
        case QualityPreset::Ultra: return "Ultra";
        case QualityPreset::Custom: return "Custom";
    }
    return "Unknown";
}

} // namespace realdash
