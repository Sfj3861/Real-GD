# RealDash

Android-first visual enhancement mod for Geometry Dash 2.2091 / Geode v6.1.0.

## Rendering direction

- **Cinematic Realism**: physically-inspired material and lighting pipeline.
- **Neural Visual Enhancement**: experimental enhancement techniques inspired by AI-assisted rendering. Not NVIDIA DLSS 5.
- **Hybrid Rendering**: combines available effects from both pipelines.

## Current implementation (v0.2.0)

- Geode project metadata targeting Geode v6.1.0 and Geometry Dash 2.2091 Android.
- Central render configuration model.
- Quality-preset to render-tuning conversion with bounded render scale.
- Conservative Android OpenGL ES capability query.
- GLES shader-program compilation/link utility with diagnostic logging.
- GLSL ES 1.00 post-processing prototypes:
  - Cinematic color grading and neighborhood glow.
  - Edge-aware local contrast enhancement.
- Independent settings for bloom, ambient occlusion, shadows, reflections, volumetrics, and neural-inspired enhancement.
- Configurable keyboard master-toggle handler (default F10).

**Important:** the shader programs are prototypes and are not connected to Geometry Dash's framebuffer yet. No real-time visual transformation is claimed until a render-target integration is implemented and tested on Android hardware.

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

1. Validate build and Android GL context.
2. Load packaged shader resources and compile them on the GL thread.
3. Integrate a reversible framebuffer capture/composite pass.
4. Add per-effect runtime toggles and quality presets.
5. Implement object/material metadata and depth approximations.
6. Prototype neural-inspired enhancement and hybrid scheduling.
7. Add optional movable touch toggle.
8. Profile and validate on real Android devices.

All expensive effects must have capability checks and a safe original-renderer fallback.
