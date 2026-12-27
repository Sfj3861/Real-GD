#include "GLRenderTarget.hpp"

#include <Geode/Geode.hpp>

#if defined(GEODE_IS_ANDROID)
#include <GLES2/gl2.h>
#endif

namespace realdash {

GLRenderTarget::~GLRenderTarget() {
    reset();
}

void GLRenderTarget::reset() {
#if defined(GEODE_IS_ANDROID)
    if (m_isBound) {
        unbind();
    }

    if (m_framebuffer) {
        const GLuint framebuffer = static_cast<GLuint>(m_framebuffer);
        glDeleteFramebuffers(1, &framebuffer);
    }
    if (m_texture) {
        const GLuint texture = static_cast<GLuint>(m_texture);
        glDeleteTextures(1, &texture);
    }
#endif

    m_framebuffer = 0;
    m_texture = 0;
    m_width = 0;
    m_height = 0;
    m_isBound = false;
}

bool GLRenderTarget::create(std::uint32_t width, std::uint32_t height) {
#if defined(GEODE_IS_ANDROID)
    reset();

    if (width == 0 || height == 0) {
        geode::log::warn("RealDash render target rejected zero dimensions.");
        return false;
    }

    GLint maxTextureSize = 0;
    glGetIntegerv(GL_MAX_TEXTURE_SIZE, &maxTextureSize);
    if (maxTextureSize <= 0 ||
        width > static_cast<std::uint32_t>(maxTextureSize) ||
        height > static_cast<std::uint32_t>(maxTextureSize)) {
        geode::log::warn(
            "RealDash render target {}x{} exceeds GLES texture limit {}.",
            width, height, maxTextureSize
        );
        return false;
    }

    // Do not mistake an earlier GL error from the game for our allocation
    // failure. The following calls are checked independently by FBO status.
    while (glGetError() != GL_NO_ERROR) {}

    GLint previousTexture = 0;
    glGetIntegerv(GL_TEXTURE_BINDING_2D, &previousTexture);

    GLuint texture = 0;
    glGenTextures(1, &texture);
    if (!texture) return false;

    glBindTexture(GL_TEXTURE_2D, texture);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexImage2D(
        GL_TEXTURE_2D, 0, GL_RGBA,
        static_cast<GLsizei>(width), static_cast<GLsizei>(height),
        0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr
    );
    const GLenum textureError = glGetError();
    glBindTexture(GL_TEXTURE_2D, static_cast<GLuint>(previousTexture));

    if (textureError != GL_NO_ERROR) {
        glDeleteTextures(1, &texture);
        geode::log::error(
            "RealDash failed to allocate render-target texture (GL error 0x{:x}).",
            static_cast<unsigned int>(textureError)
        );
        return false;
    }

    GLint previousFramebuffer = 0;
    glGetIntegerv(GL_FRAMEBUFFER_BINDING, &previousFramebuffer);

    GLuint framebuffer = 0;
    glGenFramebuffers(1, &framebuffer);
    if (!framebuffer) {
        glDeleteTextures(1, &texture);
        return false;
    }

    glBindFramebuffer(GL_FRAMEBUFFER, framebuffer);
    glFramebufferTexture2D(
        GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0,
        GL_TEXTURE_2D, texture, 0
    );

    const GLenum status = glCheckFramebufferStatus(GL_FRAMEBUFFER);
    glBindFramebuffer(GL_FRAMEBUFFER, static_cast<GLuint>(previousFramebuffer));

    if (status != GL_FRAMEBUFFER_COMPLETE) {
        glDeleteFramebuffers(1, &framebuffer);
        glDeleteTextures(1, &texture);
        geode::log::error(
            "RealDash framebuffer is incomplete (status 0x{:x}).",
            static_cast<unsigned int>(status)
        );
        return false;
    }

    m_framebuffer = framebuffer;
    m_texture = texture;
    m_width = width;
    m_height = height;
    return true;
#else
    (void)width;
    (void)height;
    return false;
#endif
}

bool GLRenderTarget::bind() {
#if defined(GEODE_IS_ANDROID)
    if (!valid() || m_isBound) return false;

    glGetIntegerv(GL_FRAMEBUFFER_BINDING, &m_previousFramebuffer);
    glGetIntegerv(GL_VIEWPORT, m_previousViewport);

    glBindFramebuffer(GL_FRAMEBUFFER, static_cast<GLuint>(m_framebuffer));
    glViewport(0, 0, static_cast<GLsizei>(m_width),
        static_cast<GLsizei>(m_height));

    m_isBound = true;
    return true;
#else
    return false;
#endif
}

void GLRenderTarget::unbind() {
#if defined(GEODE_IS_ANDROID)
    if (!m_isBound) return;

    glBindFramebuffer(
        GL_FRAMEBUFFER, static_cast<GLuint>(m_previousFramebuffer)
    );
    glViewport(
        m_previousViewport[0], m_previousViewport[1],
        m_previousViewport[2], m_previousViewport[3]
    );

    m_isBound = false;
#endif
}

} // namespace realdash
