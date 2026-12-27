# RealDash

RealDash is an experimental Android-first visual enhancement mod for Geometry Dash 2.2091 using Geode v6.1.0.

It explores configurable cinematic rendering, neural-inspired image enhancement, and a hybrid mode. The project includes a render configuration model, Android OpenGL ES capability detection, packaged shader-resource loading, shader compilation utilities, and startup validation probes.

The validation probes only confirm that shader files can be loaded and compiled in the active GLES context. They do not draw anything or modify the game's framebuffer. Real-time visual transformation remains under development. The original renderer remains the required fallback, and gameplay physics, collision boxes, and timing must remain unchanged.
