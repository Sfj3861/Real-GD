#pragma once

#include <cstdint>

namespace realdash {

// Owns an off-screen GLES2 framebuffer and its RGBA color texture.
// All methods, including destruction, require the game's GL context to be
// current on the calling thread.
class GLRenderTarget {
public:
    GLRenderTarget() = default;
    ~GLRenderTarget();

    GLRenderTarget(GLRenderTarget const&) = delete;
    GLRenderTarget& operator=(GLRenderTarget const&) = delete;

    bool create(std::uint32_t width, std::uint32_t height);
    void reset();

    bool valid() const { return m_framebuffer != 0 && m_texture != 0; }
    std::uint32_t width() const { return m_width; }
    std::uint32_t height() const { return m_height; }
    unsigned int framebuffer() const { return m_framebuffer; }
    unsigned int texture() const { return m_texture; }

    // Binds this target and remembers the previous framebuffer and viewport.
    // Call unbind() after drawing to restore the previous GL state.
    bool bind();
    void unbind();

private:
    unsigned int m_framebuffer = 0;
    unsigned int m_texture = 0;
    std::uint32_t m_width = 0;
    std::uint32_t m_height = 0;

    int m_previousFramebuffer = 0;
    int m_previousViewport[4] = {0, 0, 0, 0};
    bool m_isBound = false;
};

} // namespace realdash
