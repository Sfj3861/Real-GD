# RealDash

RealDash is an experimental Android-first visual enhancement mod for Geometry Dash 2.2091 using Geode v6.1.0.

It explores configurable cinematic rendering, neural-inspired image enhancement, and a hybrid mode. The project includes render configuration, Android OpenGL ES capability detection, packaged shader loading and validation, and an off-screen GLES2 render-target utility with texture-size and framebuffer-completeness checks.

The render target is not connected to the game's scene and does not capture or composite gameplay yet. Real-time visual transformation remains under development. The original renderer remains the required fallback, and gameplay physics, collision boxes, and timing must remain unchanged.
