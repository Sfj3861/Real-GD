# Changelog

## v0.9.0
- Reworked Cinematic Realism with a normalized filmic highlight curve, cinematic cool-shadow/warm-highlight color grading, local-contrast recovery, soft-threshold bloom, and subtle aspect-corrected vignette.
- Increased cinematic grading strength across quality presets so the effect is visibly distinguishable beyond bloom.
- Made Cinematic Realism the default rendering mode.
- Kept the shader GLES 2.0 / GLSL ES 1.00 compatible and limited the main pass to the existing five scene texture samples.
- This is a deterministic GPU post-process foundation, not yet AI inference, physically based lighting, generated shadows, or neural upscaling.
- Device-side visual and performance validation is still required.

## v0.8.0
- Added framebuffer configuration fallbacks for packed depth-stencil, separate depth-stencil, depth-only, and color-only targets.
- Cached failed framebuffer dimensions to prevent repeated allocation attempts and per-frame error spam.
- Corrected the CMake project version to match the mod version.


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

