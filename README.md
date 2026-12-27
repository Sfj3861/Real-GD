# RealDash

Android-first visual enhancement mod for Geometry Dash 2.2091 / Geode v6.1.0.

## Rendering modes

- **Cinematic Realism**: current cinematic color grading and neighborhood glow approximation.
- **Neural Visual Enhancement**: deterministic edge-aware local-detail enhancement. It is not a neural network or NVIDIA DLSS.
- **Hybrid Rendering**: when neural enhancement is enabled, runs the cinematic pass into an intermediate framebuffer and then runs the neural-inspired pass into the presentation framebuffer.

## Current implementation (v0.7.0)

- Geode project metadata targeting Geode v6.1.0 and Geometry Dash 2.2091 Android.
- Central render configuration and quality-preset tuning connected to the render loop.
- Packaged shader-resource loader using Geode's mod resources directory.
- GLES shader compilation/link utility.
- Off-screen GLES2 render target with RGBA color texture plus depth/stencil renderbuffers, size validation, framebuffer checks, and framebuffer/viewport restoration.
- GLES2 full-screen quad renderer using a reusable VBO, shader uniform bindings, and restoration of the GL state it modifies.
- Android Cocos render-loop integration through a CCDirector::drawScene hook:
  - Captures the Cocos scene into an off-screen framebuffer.
  - Calls the original drawScene() implementation.
  - Composites the captured image after the original call returns, before the Android platform presents the frame.
  - Uses a dedicated intermediate framebuffer for the two-pass Hybrid path.
  - Uses a pass-through shader when effect shaders are unavailable.
  - Checks GL object validity and recreates resources after detected EGL context loss.
- GLSL ES 1.00 post-processing:
  - Cinematic color grading and a small-neighborhood glow approximation.
  - Edge-aware local contrast enhancement (not a neural network).
- Configurable keyboard master-toggle handler (default F10).

## Current limitations

- The pipeline processes the complete Cocos scene, not individual game objects.
- Ambient occlusion, dynamic shadows, reflections, and volumetric lighting are not implemented; their settings are reserved and explicitly labelled as such.
- The current draw() return value confirms that draw commands were issued, not that the GPU output has been independently verified.
- Runtime presentation and visual output still require testing on Geometry Dash 2.2091 Android hardware.
- The floating touch button is not implemented and defaults to off.
- Performance and image quality need measurement on real Android hardware.

The original rendering path is used whenever RealDash is disabled or capture resources cannot be prepared. RealDash must not modify gameplay physics, hitboxes, or timing.

## Controls

- Keyboard shortcut is configurable through the Geode keybind setting (default F10).
- Optional floating touch button is configured but its overlay implementation is pending; it defaults to off.

## Build requirements

- Geode SDK v6.1.0
- Geometry Dash 2.2091 Android binaries
- Android NDK
- Geode CLI
- CMake 3.29+

    geode sdk install-binaries -p android64
    geode build -p android64

Use android32 for 32-bit builds.

## Next steps

1. Compile with the exact Geode v6.1.0 Android toolchain.
2. Validate scene capture and post-process presentation on device.
3. Profile GPU time and memory at each render scale.
4. Implement actual screen-space AO, shadows, reflections, and volumetric effects.
5. Add the optional movable touch toggle.

Every rendering path must preserve the game's original output as a fallback.
