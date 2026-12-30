#include "LiteRtNativeLoader.hpp"

#if defined(GEODE_IS_ANDROID)
#include <Geode/Geode.hpp>
#include <dlfcn.h>

#include <array>
#include <string>

using namespace geode::prelude;

namespace realdash {
namespace {

struct NativeHandles {
    void* runtime = nullptr;
    void* gpu = nullptr;
};

NativeHandles& handles() {
    static auto* value = new NativeHandles();
    return *value;
}

void* loadLibrary(asp::fs::Path const& path, int flags) {
    dlerror();
    void* handle = dlopen(path.c_str(), flags);
    if (!handle) {
        auto const* error = dlerror();
        log::error("RealDash LiteRT dlopen failed for '{}': {}",
            path.string(), error ? error : "unknown linker error");
        return nullptr;
    }
    log::info("RealDash loaded native library '{}'.", path.string());
    return handle;
}

} // namespace

LiteRtNativeStatus initializeLiteRtNativeRuntime() {
    LiteRtNativeStatus status;
    auto mod = Mod::get();
    if (!mod) {
        log::error("RealDash LiteRT: Geode mod handle is unavailable.");
        return status;
    }

    // Geode's Android loader does not register additional native search paths.
    // Its extracted mod runtime directory is private to the launcher process,
    // so load dependencies by absolute path instead of relying on LD_LIBRARY_PATH.
    auto const nativeDir = mod->getTempDir() / "binaries" / "android64";
    auto const runtimePath = nativeDir / "libLiteRt.so";
    if (!runtimePath.exists()) {
        log::error("RealDash LiteRT runtime missing: '{}'.", runtimePath.string());
        return status;
    }

    auto& native = handles();
    if (!native.runtime) {
        native.runtime = loadLibrary(runtimePath, RTLD_NOW | RTLD_GLOBAL);
    }
    status.runtimeLoaded = native.runtime != nullptr;

    // LiteRT releases have used different GPU accelerator filenames.
    // Try the packaged OpenCL/OpenGL plugin names without assuming one exists.
    constexpr std::array<char const*, 2> gpuNames = {
        "libLiteRtClGlAccelerator.so",
        "libLiteRtClGpuAccelerator.so"
    };

    if (!native.gpu && status.runtimeLoaded) {
        for (auto const* name : gpuNames) {
            auto const candidate = nativeDir / name;
            if (!candidate.exists()) continue;
            native.gpu = loadLibrary(candidate, RTLD_NOW | RTLD_LOCAL);
            if (native.gpu) break;
        }
    }
    status.gpuAcceleratorLoaded = native.gpu != nullptr;

    auto const modelPath =
        mod->getResourcesDir() / "vdsr_256_fp16.tflite";
    status.modelPresent = modelPath.exists();
    if (status.modelPresent) {
        log::info("RealDash VDSR model asset found: '{}'.", modelPath.string());
    } else {
        log::error("RealDash VDSR model asset missing: '{}'.", modelPath.string());
    }

    status.assetsReadyForRuntimeProbe =
        status.runtimeLoaded && status.gpuAcceleratorLoaded && status.modelPresent;

    log::info(
        "RealDash LiteRT loader smoke test: runtime={} gpu={} model={} inference_api=not_connected",
        status.runtimeLoaded ? "loaded" : "missing",
        status.gpuAcceleratorLoaded ? "loaded" : "missing",
        status.modelPresent ? "present" : "missing"
    );
    return status;
}

} // namespace realdash

#else

namespace realdash {
LiteRtNativeStatus initializeLiteRtNativeRuntime() {
    return {};
}
} // namespace realdash

#endif
