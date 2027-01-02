#pragma once
namespace realdash {
struct LiteRtNativeStatus {
 bool runtimeLoaded=false;
 bool gpuAcceleratorLoaded=false;
 bool modelPresent=false;
 bool inferenceExecuted=false;
};
// Startup validation: loads VDSR and executes one real CPU inference on a
// deterministic 256x256 luminance tensor. Not yet connected to the framebuffer.
LiteRtNativeStatus initializeLiteRtNativeRuntime();
}
