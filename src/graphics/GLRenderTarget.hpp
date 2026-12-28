#pragma once

#include <cstdint>

namespace realdash {

class GLRenderTarget {
public:
    GLRenderTarget() = default;
    ~GLRenderTarget();

    GLRenderTarget(GLRenderTarget const&) = delete;
    GLRenderTarget& operator=(GLRenderTarget const&) = delete;

    bool create(std::uint32_t width, std::uint32_t height);
    void reset();
    // Forget handles after EGL destroys the context; performs no GL calls.
    void abandon();
    bool isUsable() const;

    bool valid() const {
        // Depth and stencil are optional: GLES drivers may only support a
        // color attachment or a reduced attachment combination.
        return m_framebuffer != 0 && m_texture != 0;
    }
    std::uint32_t width() const { return m_width; }
    std::uint32_t height() const { return m_height; }
    unsigned int framebuffer() const { return m_framebuffer; }
    unsigned int texture() const { return m_texture; }

    bool bind();
    void unbind();

private:
    unsigned int m_framebuffer = 0;
    unsigned int m_texture = 0;
    unsigned int m_depthBuffer = 0;
    unsigned int m_stencilBuffer = 0;
    std::uint32_t m_width = 0;
    std::uint32_t m_height = 0;
    std::uint32_t m_failedWidth = 0;
    std::uint32_t m_failedHeight = 0;

    int m_previousFramebuffer = 0;
    int m_previousViewport[4] = {0, 0, 0, 0};
    bool m_isBound = false;
};

} // namespace realdash
