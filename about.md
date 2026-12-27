# RealDash

RealDash is an experimental Android-first visual enhancement mod for Geometry Dash 2.2091 using Geode v6.1.0.

It hooks the Cocos2d CCDirector::drawScene render function on Android, captures the scene into an off-screen GLES2 framebuffer, applies a selected full-screen shader, and composites the result back before the display buffer is presented. A neutral pass-through shader is retained as a fallback when effect shaders are unavailable.

The initial integration processes the complete Cocos scene rather than individual objects. Hybrid mode currently selects one effect pass per frame, and advanced effects such as ambient occlusion, generated shadows, reflections, and volumetric lighting remain future work. This implementation has not yet been compiled or runtime-tested on Android hardware.

The original rendering path remains available when RealDash is disabled or capture resources cannot be prepared. Gameplay physics, collision boxes, and timing must remain unchanged.
