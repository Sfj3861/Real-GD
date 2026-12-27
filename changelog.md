# Changelog

## v0.3.0
- Added a packaged shader-resource loader based on Geode's mod resources directory.
- Added Android startup validation probes for the cinematic and neural-inspired GLSL programs.
- Added explicit logging for missing, empty, or invalid shader resources.
- Updated documentation to distinguish shader validation from actual framebuffer rendering.

## v0.2.0
- Added a central render configuration model.
- Added conservative Android OpenGL ES capability detection.
- Added a GLES shader-program compilation utility.
- Added GLSL ES 1.00 cinematic and neural-inspired post-process prototypes.
- Added independent settings for bloom, ambient occlusion, shadows, reflections, volumetrics, and neural-inspired enhancement.
- Corrected the Geode target to the exact v6.1.0 version.
- Documented that the shader prototypes are not yet connected to the game's framebuffer.

## v0.1.0
- Initial Android-first Geode project scaffold.
- Target Geometry Dash 2.2091 and Geode 6.1.0.
- Added initial configurable keyboard toggle handler.
