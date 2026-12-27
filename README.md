# RealDash

Android-first visual enhancement mod for Geometry Dash 2.2091 / Geode v6.1.0.

## Rendering direction

- **Cinematic Realism**: physically-inspired material and lighting pipeline.
- **Neural Visual Enhancement**: experimental enhancement techniques inspired by AI-assisted rendering. Not NVIDIA DLSS 5.
- **Hybrid Rendering**: combines available effects from both pipelines.

## Current implementation (v0.3.0)

- Geode project metadata targeting Geode v6.1.0 and Geometry Dash 2.2091 Android.
- Central render configuration model and quality-preset tuning.
- Conservative Android OpenGL ES capability query.
- Packaged shader-resource loader using Geode's mod resources directory.
- GLES shader compilation/link utility with diagnostic logging.
- Startup shader validation probes for both packaged fragment shaders on Android.
- GLSL ES 1.00 post-processing prototypes:
  - Cinematic color grading and neighborhood glow.
  - Edge-aware local contrast enhancement.
- Configurable keyboard master-toggle handler (default F10).

**Important:** startup validation only checks that resources can be read and shaders compile in the current GLES context. The programs are discarded after validation and are not connected to Geometry Dash's framebuffer. No real-time visual transformation is claimed yet.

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
2. Integrate a reversible framebuffer capture/composite pass.
3. Retain and manage shader programs across the render lifecycle.
4. Add per-effect runtime toggles and quality presets.
5. Implement object/material metadata and depth approximations.
6. Prototype neural-inspired enhancement and hybrid scheduling.
7. Add optional movable touch toggle.
8. Profile and validate on real Android devices.

All expensive effects must have capability checks and a safe original-renderer fallback.
