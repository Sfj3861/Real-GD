#pragma once

#include <cstdint>

#include "GLShaderProgram.hpp"

namespace realdash {

// Uniform values shared by the packaged post-process fragment shaders.
struct FullscreenPassSettings {
    float bloomStrength = 0.35f;
    float contrast = 1.08f;
    float saturation = 1.08f;
    float neuralStrength = 0.35f;
    bool enabled = true;
};

// Draws a texture across the currently bound framebuffer using a GLES2 shader.
// The caller owns framebuffer/viewport selection and must ensure inputTexture
// is not attached to the active draw framebuffer (no texture feedback loop).
//
// GL program, texture-unit state, array-buffer binding, vertex attribute
// pointers/enables, and blend/depth/scissor/cull enables are restored before
// returning. All calls require the game's current GL context.
class GLFullscreenRenderer {
public:
    bool draw(
        GLShaderProgram const& program,
        unsigned int inputTexture,
        std::uint32_t width,
        std::uint32_t height,
        FullscreenPassSettings const& settings = {},
        unsigned int historyTexture = 0,
        bool historyValid = false,
        float temporalStrength = 0.0f
    ) const;

private:
    // Reused VBO; recreated automatically if the EGL context is lost.
    mutable unsigned int m_vertexBuffer = 0;
    mutable bool m_vertexBufferNeedsUpload = true;
};

} // namespace realdash
