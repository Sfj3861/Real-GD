# Changelog

## v0.9.0
- Reworked Cinematic Realism with a normalized filmic highlight shoulder, cool-shadow/warm-highlight color grading, local-contrast recovery, soft-threshold bloom, and subtle aspect-corrected vignette.
- Increased cinematic grading strength across quality presets so the effect is visibly distinguishable beyond bloom.
- Made Cinematic Realism the default rendering mode.
- Kept the shader GLES 2.0 / GLSL ES 1.00 compatible with four-neighbour scene sampling.
- This is a deterministic GPU post-process foundation, not AI inference, physically based lighting, generated shadows, or neural upscaling.
- Device-side visual and performance validation is still required.

## v0.8.0
- Added framebuffer configuration fallbacks for packed depth-stencil, separate depth-stencil, depth-only, and color-only targets.
- Cached failed framebuffer dimensions to prevent repeated allocation attempts and per-frame error spam.
- Corrected the CMake project version to match the mod version.

## v0.7.0
- Moved scene composition to run after the original Android CCDirector::drawScene() call returns, instead of relying on the CCEGLView::swapBuffers() hook.
- Added a dedicated intermediate framebuffer for Hybrid mode.
- Hybrid mode runs the cinematic shader first and the neural-inspired detail shader second when both programs are available and enhancement is enabled.
- Connected quality-preset tuning to render scale and shader parameters.
- Neural mode selects the neural shader independently of the Hybrid enhancement toggle.
- Added diagnostics when scene or intermediate framebuffer creation fails.
- Updated setting descriptions to identify advanced effects that are still reserved and not implemented.
- Added Android pull-request builds to the GitHub Actions workflow.
- Runtime behavior requires validation on Geometry Dash 2.2091 Android hardware.

## v0.6.0
- Hooked Android CCDirector::drawScene to capture the Cocos scene in an off-screen GLES2 framebuffer.
- Added a swapBuffers composition hook, later replaced by post-drawScene composition in v0.7.0.
- Added a neutral pass-through shader fallback if effect resources fail to load or compile.
- Added viewport-based render-target resizing and render-scale handling.
- Added depth and stencil renderbuffers to preserve Cocos clipping/depth operations during scene capture.
- Switched the fullscreen quad to a reusable VBO.
- Added GL object validity checks and resource recreation after EGL context loss.
- Extended fullscreen state preservation to include stencil testing and color write masks.

## v0.5.0
- Added a GLES2 full-screen quad renderer for texture-based post-processing.
- Added cinematic and neural-inspired shader uniform bindings.
- Added explicit restoration of GL program, texture, array-buffer, vertex-attribute, and rasterization-enable state.
- Documented that the renderer was not yet attached to Geometry Dash's gameplay render loop.

## v0.4.0
- Added a GLES2 off-screen render-target owner.
- Added RGBA texture allocation with linear filtering and clamp-to-edge.
- Added maximum texture-size and framebuffer-completeness checks.
- Added framebuffer bind/unbind helpers that restore the previous framebuffer and viewport.

## v0.3.0
- Added a packaged shader-resource loader based on Geode's mod resources directory.
- Added Android startup validation probes for the cinematic and neural-inspired GLSL programs.
- Added explicit logging for missing, empty, or invalid shader resources.

## v0.2.0
- Added a central render configuration model.
- Added conservative Android OpenGL ES capability detection.
- Added a GLES shader-program compilation utility.
- Added GLSL ES 1.00 cinematic and neural-inspired post-process prototypes.
- Added independent settings for bloom, ambient occlusion, shadows, reflections, volumetrics, and neural-inspired enhancement.

## v0.1.0
- Initial Android-first Geode project scaffold.
- Target Geometry Dash 2.2091 and Geode 6.1.0.
- Added initial configurable keyboard toggle handler.


## v0.10.0 — Temporal Screen Analysis

- Added a frame-to-frame screen analysis pass using the current frame and the previous captured frame.
- Added motion-sensitive history rejection to reduce temporal trails when pixels change significantly.
- Added neighbourhood clamping to reduce ghosting around moving edges.
- Added persistent frame history with reset on render-target resize or GL context loss.
- The temporal pass is a deterministic GPU shader, not a neural network or semantic AI model. It currently analyses visual pixel changes rather than understanding Geometry Dash objects or gameplay.
- Android device validation and performance profiling are required before treating this as production-ready.
