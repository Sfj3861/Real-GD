#pragma once

namespace realdash {

struct LiteRtNativeStatus {
    bool runtimeLoaded = false;
    bool gpuAcceleratorLoaded = false;
    bool modelPresent = false;
    bool assetsReadyForRuntimeProbe = false;
};

// Loads packaged Android ARM64 LiteRT shared objects from Geode's private
// mod runtime directory and validates the packaged VDSR model asset.
// This is a loader smoke test only; it does not create a CompiledModel or
// execute inference.
LiteRtNativeStatus initializeLiteRtNativeRuntime();

} // namespace realdash
