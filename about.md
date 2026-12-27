# RealDash

RealDash is an experimental Android-first visual enhancement mod for Geometry Dash 2.2091 using Geode v6.1.0.

It hooks CCDirector::drawScene to begin off-screen scene capture and CCEGLView::swapBuffers to composite the processed texture immediately before the display buffers are exchanged. A neutral pass-through shader is retained as a fallback when effect shaders are unavailable.

The initial integration processes the complete Cocos scene rather than individual objects. Hybrid mode currently selects one effect pass per frame, and advanced effects such as ambient occlusion, generated shadows, reflections, and volumetric lighting remain future work. This implementation has not yet been compiled or runtime-tested on Android hardware.

The original rendering path remains available when RealDash is disabled or capture resources cannot be prepared. Gameplay physics, collision boxes, and timing must remain unchanged.
