# RealDash

Android-first visual enhancement mod for Geometry Dash 2.2091 / Geode v6.1.0.

## Rendering direction

- **Cinematic Realism**: physically-inspired material and lighting pipeline.
- **Neural Visual Enhancement**: experimental enhancement techniques inspired by AI-assisted rendering. Not NVIDIA DLSS 5.
- **Hybrid Rendering**: selects the available cinematic or neural-inspired image pass according to the neural enhancement setting.

## Current implementation (v0.6.0)

- Geode project metadata targeting Geode v6.1.0 and Geometry Dash 2.2091 Android.
- Central render configuration model and quality-preset tuning.
- Conservative Android OpenGL ES capability query.
- Packaged shader-resource loader using Geode's mod resources directory.
- GLES shader compilation/link utility.
- Off-screen GLES2 render target with RGBA color texture plus depth/stencil renderbuffers, size validation, framebuffer checks, and framebuffer/viewport restoration.
- GLES2 full-screen quad renderer using a reusable VBO, shader uniform bindings, and restoration of the GL state it modifies.
- **Android Cocos render-loop integration** through a CCDirector::drawScene hook:
  - Captures the Cocos scene into the off-screen framebuffer.
  - Runs the selected post-process shader.
  - Intercepts CCEGLView::swapBuffers and composites immediately before the front/back buffer exchange, avoiding a one-frame-late composite.
  - Uses a neutral pass-through shader if an effect shader cannot be loaded or compiled.
  - Recreates invalid GL resources after EGL context loss and resizes the capture target when the viewport changes.
- GLSL ES 1.00 post-processing:
  - Cinematic color grading and neighborhood glow approximation.
  - Edge-aware local contrast enhancement (not a neural network).
- Configurable keyboard master-toggle handler (default F10).

## Current limitations

- The initial render-loop integration processes the complete Cocos scene, not individual game objects.
- Hybrid mode currently selects one post-process shader per frame; it does not yet chain both effects.
- Ambient occlusion, dynamic shadows, reflections, and volumetric lighting are settings for future passes and are not implemented.
- render_scale changes the off-screen capture resolution; performance and image quality need measurement on real Android hardware.
- The hook has not yet been compiled or runtime-tested on a Geometry Dash 2.2091 Android installation. Treat this version as experimental and keep a way to disable the mod if the device has rendering issues.

The original rendering path is used whenever RealDash is disabled or the capture target/shaders cannot be prepared. RealDash must not modify gameplay physics, hitboxes, or timing.

## Controls

- Keyboard shortcut is configurable through the Geode keybind setting (default F10).
- Optional floating touch button is configured but its overlay implementation is pending; it defaults to off.

## Build requirements

- Geode SDK v6.1.0
- Geometry Dash 2.2091 Android binaries
- Android NDK
- Geode CLI
- CMake 3.29+

```sh
geode sdk install-binaries -p android64
geode build -p android64
```

Use `android32` for 32-bit builds.

## Next steps

1. Compile with the exact Geode v6.1.0 Android toolchain.
2. Test scene capture, composition, context recreation, and scene transitions on hardware.
3. Profile GPU time and memory at each render scale.
4. Add a true two-pass hybrid pipeline.
5. Implement per-object/material metadata and depth approximations.
6. Add the optional movable touch toggle.

Every rendering path must preserve the game's original output as a fallback.


## Experimental AI research: DINOv2 ViT-S/14

An offline feature-extraction pipeline is available in `ai/dinov2/`. It uses
the official pretrained DINOv2 ViT-S/14 backbone to extract global and spatial
features from screenshot RGB pixels, without captions, OCR, EXIF descriptions,
or text labels. See [ai/dinov2/README.md](ai/dinov2/README.md) for setup.

This is not yet part of the Android mod or a live per-frame inference system.
The next deployment stage requires a compact exported model and device-side
latency/memory validation before runtime integration.
