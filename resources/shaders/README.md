# Shader resources

RealDash packages its GLSL resources through the `resources.files` entry in `mod.json` and reads them from `Mod::get()->getResourcesDir()`.

## Files

- `fullscreen.vert`: shared full-screen vertex shader.
- `cinematic.frag`: cinematic color grading and neighborhood glow prototype.
- `neural_approx.frag`: edge-aware local contrast enhancement prototype.

On Android startup, RealDash reads these files and compiles both fragment variants against the shared vertex shader. These are validation probes only; the temporary programs are discarded and no framebuffer pass is performed yet.

Keep shaders compatible with OpenGL ES 2.0 / GLSL ES 1.00 unless a separately capability-checked variant is added. Every future rendering path must preserve the game's original output as a fallback.
