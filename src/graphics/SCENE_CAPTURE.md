# Cocos scene capture (diagnostic stage)

The capture bridge is intentionally observational. It hooks CCSprite::draw and
CCParticleSystemQuad::draw, copies sprite texture name, quad UVs, world affine
transformed vertices, displayed RGB/opacity and z-order into SceneExtractor,
then always calls the original Cocos draw method.

It does not replace Cocos rendering and is not a complete scene recorder.

Known coverage limits:
- CCSpriteBatchNode may submit atlas geometry without invoking each child's
  CCSprite::draw hook. Those sprites are not guaranteed to be counted.
- Particle systems are counted, not converted into particle draw instances.
  Cocos continues to render their live particles normally.
- Custom CCNode::draw implementations, labels, grids, masks, render textures,
  shaders and other non-CCSprite primitives are not captured.
- The initial layer key is the node's local z-order. Exact cross-parent visit
  order is represented by capture sequence only where hooks are invoked;
  a future visitor-level recorder must encode the full traversal path.
- Blend functions are not yet stored in SpriteDraw. The original Cocos draw
  remains authoritative, so this limitation cannot alter the visible frame.

The snapshot is diagnostic data only. Do not feed it to GLSceneRenderer for
presentation until batching, blend modes, particle geometry and custom nodes
have explicit capture implementations and visual parity tests.
