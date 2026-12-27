# RealDash

RealDash is an Android-first Geode mod project for Geometry Dash 2.2091 and Geode 6.1.0.

Its goal is to build a configurable visual enhancement pipeline with three selectable modes:

- **Cinematic Realism** — physically-inspired materials, lighting, shadows and depth effects.
- **Neural Visual Enhancement** — experimental image/scene enhancement techniques inspired by AI-assisted rendering. This is not NVIDIA DLSS 5.
- **Hybrid Rendering** — a configurable combination of both approaches.

## Input and controls

- Configurable keyboard shortcut for toggling the master RealDash graphics setting (default: F10).
- Optional floating touch button is planned, disabled by default.
- The floating button is intended to be movable and independently configurable.
- Visual effects must never modify gameplay physics, collision boxes, or timing.

## Android build

Requirements:
- Geode SDK 6.1.0
- Geometry Dash 2.2091 Android binaries
- Android NDK
- Geode CLI

Install Android binaries and build:

```sh
geode sdk install-binaries -p android64
geode build -p android64
```

For 32-bit Android, use `android32` instead.

## Development status

The repository currently contains the initial project scaffold, Geode settings, and a working keybind handler that toggles the master graphics setting. The actual renderer integration, visual engines, touch overlay, and shader effects are not implemented yet.

## Architecture principles

1. Preserve original gameplay behavior.
2. Keep the original renderer available as a safe fallback.
3. Make every expensive effect independently configurable.
4. Detect unsupported graphics capabilities and disable unsupported effects gracefully.
5. Profile on real Android hardware before enabling costly effects by default.
