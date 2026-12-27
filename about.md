# RealDash

RealDash is an experimental Android-first visual enhancement mod for Geometry Dash 2.2091 using Geode v6.1.0.

It explores configurable cinematic rendering, neural-inspired image enhancement, and a hybrid mode. The project includes render configuration, Android OpenGL ES capability detection, packaged shader loading and validation, an off-screen GLES2 render-target utility, and a full-screen quad renderer that can apply the packaged post-process shaders to a supplied texture.

The full-screen renderer is not connected to the game's scene or final framebuffer and does not capture or composite gameplay yet. Real-time visual transformation remains under development. The original renderer remains the required fallback, and gameplay physics, collision boxes, and timing must remain unchanged.
