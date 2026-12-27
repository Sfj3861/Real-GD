# RealDash

Android-first visual enhancement mod for Geometry Dash 2.2091 / Geode 6.1.0.

## Rendering direction

- **Cinematic Realism**: physically-inspired material and lighting pipeline.
- **Neural Visual Enhancement**: experimental enhancement techniques inspired by AI-assisted rendering. Not NVIDIA DLSS 5.
- **Hybrid Rendering**: combines available effects from both pipelines.

## Current implementation

- Geode project scaffold and metadata.
- Central render configuration model.
- Conservative Android OpenGL ES capability query.
- GLSL ES 1.00 post-processing prototypes for color grading/glow and edge-aware local contrast.
- Configurable keyboard master-toggle handler.

**Important:** the shaders are prototypes and are not connected to Geometry Dash's framebuffer yet. No real-time visual transformation is claimed until the render-target hook is implemented and tested on Android hardware.

## Controls

- Keyboard shortcut is configurable through the Geode keybind setting (default F10).
- Optional floating touch button setting exists and defaults to off; overlay implementation is pending.
- Toggling RealDash changes only its graphics-enabled setting. It does not alter physics, hitboxes, or timing.

## Build requirements

- Geode SDK 6.1.0
- Geometry Dash 2.2091 Android binaries
- Android NDK and Geode CLI

```sh
geode sdk install-binaries -p android64
geode build -p android64
```

Use `android32` for 32-bit builds.

## Roadmap

1. Validate build and Android GL context.
2. Integrate a reversible framebuffer capture/composite pass.
3. Add effect toggles and quality presets.
4. Implement object/material metadata and depth approximations.
5. Prototype neural-inspired enhancement and hybrid scheduling.
6. Add optional movable touch toggle.
7. Profile and validate on real devices.

All expensive effects must have capability checks and a safe original-renderer fallback.
