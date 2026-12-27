# RealDash

Android-first visual enhancement mod for Geometry Dash 2.2091 / Geode v6.1.0.

## Rendering direction

- **Cinematic Realism**: physically-inspired material and lighting pipeline.
- **Neural Visual Enhancement**: experimental enhancement techniques inspired by AI-assisted rendering. Not NVIDIA DLSS 5.
- **Hybrid Rendering**: combines available effects from both pipelines.

## Current implementation (v0.4.0)

- Geode project metadata targeting Geode v6.1.0 and Geometry Dash 2.2091 Android.
- Central render configuration model and quality-preset tuning.
- Conservative Android OpenGL ES capability query.
- Packaged shader-resource loader using Geode's mod resources directory.
- GLES shader compilation/link utility and Android startup shader validation.
- Off-screen GLES2 render-target owner:
  - RGBA texture allocation with linear filtering and clamp-to-edge.
  - GPU maximum texture-size validation.
  - Framebuffer completeness validation.
  - Bind/unbind helpers that restore the previous framebuffer and viewport.
- GLSL ES 1.00 post-processing prototypes:
  - Cinematic color grading and neighborhood glow.
  - Edge-aware local contrast enhancement.
- Configurable keyboard master-toggle handler (default F10).

**Important:** the render-target class is infrastructure only. It is not yet attached to Geometry Dash's scene or framebuffer, and it does not capture or composite gameplay. Shader validation is also separate from rendering. No real-time visual transformation is claimed yet.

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
3. Add a full-screen quad renderer with explicit GL-state preservation.
4. Retain shader programs across the render lifecycle.
5. Add per-effect runtime toggles and quality presets.
6. Implement object/material metadata and depth approximations.
7. Prototype neural-inspired enhancement and hybrid scheduling.
8. Add optional movable touch toggle and profile on real devices.

Every rendering path must preserve the game's original output as a fallback.
