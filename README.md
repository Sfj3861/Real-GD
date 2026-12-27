# RealDash

Android-first visual enhancement mod for Geometry Dash 2.2091 / Geode v6.1.0.

## Rendering direction

- **Cinematic Realism**: physically-inspired material and lighting pipeline.
- **Neural Visual Enhancement**: experimental enhancement techniques inspired by AI-assisted rendering. Not NVIDIA DLSS 5.
- **Hybrid Rendering**: combines available effects from both pipelines.

## Current implementation (v0.5.0)

- Geode project metadata targeting Geode v6.1.0 and Geometry Dash 2.2091 Android.
- Central render configuration model and quality-preset tuning.
- Conservative Android OpenGL ES capability query.
- Packaged shader-resource loader using Geode's mod resources directory.
- GLES shader compilation/link utility and Android startup shader validation.
- Off-screen GLES2 render-target owner with RGBA texture allocation, size validation, framebuffer checks, and framebuffer/viewport restoration.
- **GLES2 full-screen quad renderer**:
  - Draws a supplied 2D texture across the currently bound framebuffer.
  - Supports the uniforms used by both packaged post-process shaders.
  - Restores the previous GL program, texture-unit binding, array-buffer binding, vertex attribute pointers/enables, and blend/depth/scissor/cull enables.
  - Leaves framebuffer and viewport selection to its caller.
- GLSL ES 1.00 post-processing prototypes:
  - Cinematic color grading and neighborhood glow.
  - Edge-aware local contrast enhancement.
- Configurable keyboard master-toggle handler (default F10).

**Important:** the full-screen renderer is a reusable render-pass component, not yet connected to Geometry Dash's scene or final framebuffer. It does not capture gameplay or automatically composite the processed image onto the screen. A caller must supply a valid input texture and a compatible shader, bind the desired output framebuffer, and set its viewport. No real-time visual transformation is claimed yet.

## Controls

- Keyboard shortcut is configurable through the Geode keybind setting.
- Optional floating touch button is configured but its overlay implementation is pending; it defaults to off.
- Toggling RealDash changes only its graphics-enabled setting. It does not alter physics, hitboxes, or timing.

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

## Roadmap

1. Build and validate on Android hardware.
2. Integrate a reversible scene/framebuffer capture and composite pass.
3. Retain shader programs and render targets across the render lifecycle.
4. Connect render modes, quality presets, and effect toggles to actual pass settings.
5. Implement object/material metadata and depth approximations.
6. Prototype neural-inspired enhancement and hybrid scheduling.
7. Add optional movable touch toggle and profile on real devices.

Every rendering path must preserve the game's original output as a fallback.
