#include "GLRenderTarget.hpp"

#include <Geode/Geode.hpp>

#if defined(GEODE_IS_ANDROID)
#include <GLES2/gl2.h>
#include <GLES2/gl2ext.h>
#include <cstring>
#endif

namespace realdash {

GLRenderTarget::~GLRenderTarget() {
    reset();
}

void GLRenderTarget::abandon() {
    m_framebuffer = 0;
    m_texture = 0;
    m_depthBuffer = 0;
    m_stencilBuffer = 0;
    m_width = 0;
    m_height = 0;
    m_failedWidth = 0;
    m_failedHeight = 0;
    m_isBound = false;
}

bool GLRenderTarget::isUsable() const {
#if defined(GEODE_IS_ANDROID)
    return valid() &&
        glIsFramebuffer(static_cast<GLuint>(m_framebuffer)) == GL_TRUE &&
        glIsTexture(static_cast<GLuint>(m_texture)) == GL_TRUE &&
        (!m_depthBuffer ||
            glIsRenderbuffer(static_cast<GLuint>(m_depthBuffer)) == GL_TRUE) &&
        (!m_stencilBuffer ||
            m_stencilBuffer == m_depthBuffer ||
            glIsRenderbuffer(static_cast<GLuint>(m_stencilBuffer)) == GL_TRUE);
#else
    return false;
#endif
}

void GLRenderTarget::reset() {
#if defined(GEODE_IS_ANDROID)
    if (m_isBound) unbind();

    if (m_framebuffer) {
        const GLuint framebuffer = static_cast<GLuint>(m_framebuffer);
        glDeleteFramebuffers(1, &framebuffer);
    }
    if (m_texture) {
        const GLuint texture = static_cast<GLuint>(m_texture);
        glDeleteTextures(1, &texture);
    }
    if (m_depthBuffer) {
        const GLuint depth = static_cast<GLuint>(m_depthBuffer);
        glDeleteRenderbuffers(1, &depth);
    }
    if (m_stencilBuffer && m_stencilBuffer != m_depthBuffer) {
        const GLuint stencil = static_cast<GLuint>(m_stencilBuffer);
        glDeleteRenderbuffers(1, &stencil);
    }
#endif
    abandon();
}

bool GLRenderTarget::create(std::uint32_t width, std::uint32_t height) {
#if defined(GEODE_IS_ANDROID)
    // A failed size is not retried every frame. reset()/abandon() clears this
    // cache, and a viewport size change naturally gets a new attempt.
    if (m_failedWidth == width && m_failedHeight == height) return false;

    reset();

    auto markFailed = [&]() {
        m_failedWidth = width;
        m_failedHeight = height;
        return false;
    };

    if (width == 0 || height == 0) return markFailed();

    GLint maxTextureSize = 0;
    glGetIntegerv(GL_MAX_TEXTURE_SIZE, &maxTextureSize);
    if (maxTextureSize <= 0 ||
        width > static_cast<std::uint32_t>(maxTextureSize) ||
        height > static_cast<std::uint32_t>(maxTextureSize)) {
        geode::log::warn(
            "RealDash render target {}x{} exceeds GLES texture limit {}.",
            width, height, maxTextureSize
        );
        return markFailed();
    }

    GLint previousActiveTexture = GL_TEXTURE0;
    glGetIntegerv(GL_ACTIVE_TEXTURE, &previousActiveTexture);
    GLint previousTexture = 0;
    glGetIntegerv(GL_TEXTURE_BINDING_2D, &previousTexture);

    GLuint texture = 0;
    glGenTextures(1, &texture);
    if (!texture) {
        geode::log::error("RealDash could not allocate the scene color texture.");
        return markFailed();
    }

    glBindTexture(GL_TEXTURE_2D, texture);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA,
        static_cast<GLsizei>(width), static_cast<GLsizei>(height),
        0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
    glBindTexture(GL_TEXTURE_2D, static_cast<GLuint>(previousTexture));
    glActiveTexture(static_cast<GLenum>(previousActiveTexture));

    GLint previousFramebuffer = 0;
    glGetIntegerv(GL_FRAMEBUFFER_BINDING, &previousFramebuffer);
    GLint previousRenderbuffer = 0;
    glGetIntegerv(GL_RENDERBUFFER_BINDING, &previousRenderbuffer);

    GLenum lastStatus = GL_FRAMEBUFFER_UNSUPPORTED;

    // Try the most complete configuration first. Some GLES drivers reject
    // separate depth/stencil attachments but accept the packed OES format.
    auto tryConfiguration = [&](bool packed, bool useDepth, bool useStencil,
                                char const* label) -> bool {
        GLuint framebuffer = 0;
        GLuint depthBuffer = 0;
        GLuint stencilBuffer = 0;

        glGenFramebuffers(1, &framebuffer);
        if (!framebuffer) return false;

        if (packed) {
#ifdef GL_DEPTH24_STENCIL8_OES
            glGenRenderbuffers(1, &depthBuffer);
            if (depthBuffer) {
                glBindRenderbuffer(GL_RENDERBUFFER, depthBuffer);
                glRenderbufferStorage(GL_RENDERBUFFER,
                    GL_DEPTH24_STENCIL8_OES,
                    static_cast<GLsizei>(width),
                    static_cast<GLsizei>(height));
                stencilBuffer = depthBuffer;
            }
#else
            glDeleteFramebuffers(1, &framebuffer);
            return false;
#endif
        } else {
            if (useDepth) {
                glGenRenderbuffers(1, &depthBuffer);
                if (depthBuffer) {
                    glBindRenderbuffer(GL_RENDERBUFFER, depthBuffer);
                    glRenderbufferStorage(GL_RENDERBUFFER,
                        GL_DEPTH_COMPONENT16,
                        static_cast<GLsizei>(width),
                        static_cast<GLsizei>(height));
                }
            }
            if (useStencil) {
                glGenRenderbuffers(1, &stencilBuffer);
                if (stencilBuffer) {
                    glBindRenderbuffer(GL_RENDERBUFFER, stencilBuffer);
                    glRenderbufferStorage(GL_RENDERBUFFER,
                        GL_STENCIL_INDEX8,
                        static_cast<GLsizei>(width),
                        static_cast<GLsizei>(height));
                }
            }
        }

        const bool allocationsValid =
            (!useDepth || depthBuffer != 0) &&
            (!useStencil || stencilBuffer != 0) &&
            (!packed || depthBuffer != 0);

        if (allocationsValid) {
            glBindFramebuffer(GL_FRAMEBUFFER, framebuffer);
            glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0,
                GL_TEXTURE_2D, texture, 0);
            if (useDepth) {
                glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT,
                    GL_RENDERBUFFER, depthBuffer);
            }
            if (useStencil) {
                glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_STENCIL_ATTACHMENT,
                    GL_RENDERBUFFER, stencilBuffer);
            }
            lastStatus = glCheckFramebufferStatus(GL_FRAMEBUFFER);
        }

        glBindFramebuffer(GL_FRAMEBUFFER,
            static_cast<GLuint>(previousFramebuffer));
        glBindRenderbuffer(GL_RENDERBUFFER,
            static_cast<GLuint>(previousRenderbuffer));

        if (allocationsValid && lastStatus == GL_FRAMEBUFFER_COMPLETE) {
            m_framebuffer = framebuffer;
            m_texture = texture;
            m_depthBuffer = depthBuffer;
            m_stencilBuffer = stencilBuffer;
            m_width = width;
            m_height = height;
            geode::log::info(
                "RealDash framebuffer configuration '{}' accepted ({}x{}).",
                label, width, height
            );
            return true;
        }

        if (depthBuffer) glDeleteRenderbuffers(1, &depthBuffer);
        if (stencilBuffer && stencilBuffer != depthBuffer) {
            glDeleteRenderbuffers(1, &stencilBuffer);
        }
        glDeleteFramebuffers(1, &framebuffer);
        geode::log::warn(
            "RealDash framebuffer configuration '{}' rejected (0x{:x}).",
            label, static_cast<unsigned int>(lastStatus)
        );
        return false;
    };

    bool packedSupported = false;
#ifdef GL_DEPTH24_STENCIL8_OES
    const auto* extensions = reinterpret_cast<char const*>(glGetString(GL_EXTENSIONS));
    packedSupported = extensions &&
        std::strstr(extensions, "GL_OES_packed_depth_stencil") != nullptr;
#endif

    bool complete = false;
    if (packedSupported) {
        complete = tryConfiguration(true, true, true, "packed depth-stencil");
    }
    if (!complete) {
        complete = tryConfiguration(false, true, true, "separate depth-stencil");
    }
    if (!complete) {
        complete = tryConfiguration(false, true, false, "depth-only");
    }
    if (!complete) {
        complete = tryConfiguration(false, false, false, "color-only");
    }

    if (!complete) {
        glDeleteTextures(1, &texture);
        geode::log::error(
            "RealDash could not create a supported framebuffer (last status 0x{:x}).",
            static_cast<unsigned int>(lastStatus)
        );
        return markFailed();
    }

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
    glBindFramebuffer(GL_FRAMEBUFFER, static_cast<GLuint>(m_previousFramebuffer));
    glViewport(m_previousViewport[0], m_previousViewport[1],
        m_previousViewport[2], m_previousViewport[3]);
    m_isBound = false;
#endif
}

} // namespace realdash
