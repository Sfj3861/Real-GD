# Changelog

## v0.6.0
- Hooked Android CCDirector::drawScene to begin capturing the Cocos scene in an off-screen GLES2 framebuffer.
- Hooked CCEGLView::swapBuffers to composite the processed frame immediately before the display-buffer exchange.
- Added a neutral pass-through shader fallback if effect resources fail to load or compile.
- Added viewport-based render-target resizing and render-scale handling.
- Added depth and stencil renderbuffers to preserve Cocos clipping/depth operations during scene capture.
- Switched the fullscreen quad to a reusable VBO instead of client-side vertex data.
- Added GL object validity checks and resource recreation after EGL context loss.
- Extended fullscreen state preservation to include stencil testing and color write masks.
- Documented current limitations: full-scene processing, single-pass hybrid selection, and unimplemented advanced effects.
- Marked Android build and runtime verification as pending.

## v0.5.0
- Added a GLES2 full-screen quad renderer for texture-based post-processing.
- Added the cinematic and neural-inspired shader uniform bindings.
- Added explicit restoration of GL program, texture, array-buffer, vertex-attribute, and rasterization-enable state.
- Documented the caller contract: input texture, output framebuffer, and viewport are managed externally.
- Clarified that the renderer is not yet attached to Geometry Dash's gameplay render loop.

## v0.4.0
- Added a GLES2 off-screen render-target owner.
- Added RGBA texture allocation with linear filtering and clamp-to-edge.
- Added maximum texture-size and framebuffer-completeness checks.
- Added framebuffer bind/unbind helpers that restore the previous framebuffer and viewport.
- Documented that the render target is infrastructure and is not connected to gameplay rendering.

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
