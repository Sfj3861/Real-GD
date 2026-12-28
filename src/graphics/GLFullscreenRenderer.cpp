#include "GLFullscreenRenderer.hpp"

#include <Geode/Geode.hpp>

#if defined(GEODE_IS_ANDROID)
#include <GLES2/gl2.h>
#endif

namespace realdash {

#if defined(GEODE_IS_ANDROID)
namespace {

struct AttributeState {
    GLint enabled = GL_FALSE;
    GLint size = 4;
    GLint type = GL_FLOAT;
    GLint normalized = GL_FALSE;
    GLint stride = 0;
    GLint buffer = 0;
    void* pointer = nullptr;
};

struct GLState {
    GLint program = 0;
    GLint arrayBuffer = 0;
    GLint activeTexture = GL_TEXTURE0;
    GLint texture0 = 0;
    GLint texture1 = 0;
    AttributeState position;
    AttributeState texCoord;
    GLboolean blend = GL_FALSE;
    GLboolean depth = GL_FALSE;
    GLboolean scissor = GL_FALSE;
    GLboolean cull = GL_FALSE;
    GLboolean stencil = GL_FALSE;
    GLboolean colorMask[4] = {GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE};
};

void captureAttribute(GLuint index, AttributeState& state) {
    glGetVertexAttribiv(index, GL_VERTEX_ATTRIB_ARRAY_ENABLED, &state.enabled);
    glGetVertexAttribiv(index, GL_VERTEX_ATTRIB_ARRAY_SIZE, &state.size);
    glGetVertexAttribiv(index, GL_VERTEX_ATTRIB_ARRAY_TYPE, &state.type);
    glGetVertexAttribiv(index, GL_VERTEX_ATTRIB_ARRAY_NORMALIZED, &state.normalized);
    glGetVertexAttribiv(index, GL_VERTEX_ATTRIB_ARRAY_STRIDE, &state.stride);
    glGetVertexAttribiv(index, GL_VERTEX_ATTRIB_ARRAY_BUFFER_BINDING, &state.buffer);
    glGetVertexAttribPointerv(index, GL_VERTEX_ATTRIB_ARRAY_POINTER, &state.pointer);
}

void restoreAttribute(GLuint index, AttributeState const& state) {
    glBindBuffer(GL_ARRAY_BUFFER, static_cast<GLuint>(state.buffer));
    glVertexAttribPointer(
        index, state.size, static_cast<GLenum>(state.type),
        static_cast<GLboolean>(state.normalized), state.stride, state.pointer
    );
    if (state.enabled == GL_TRUE) glEnableVertexAttribArray(index);
    else glDisableVertexAttribArray(index);
}

GLState captureState() {
    GLState state;
    glGetIntegerv(GL_CURRENT_PROGRAM, &state.program);
    glGetIntegerv(GL_ARRAY_BUFFER_BINDING, &state.arrayBuffer);
    glGetIntegerv(GL_ACTIVE_TEXTURE, &state.activeTexture);

    glActiveTexture(GL_TEXTURE0);
    glGetIntegerv(GL_TEXTURE_BINDING_2D, &state.texture0);
    glActiveTexture(GL_TEXTURE1);
    glGetIntegerv(GL_TEXTURE_BINDING_2D, &state.texture1);
    glActiveTexture(static_cast<GLenum>(state.activeTexture));

    captureAttribute(0, state.position);
    captureAttribute(1, state.texCoord);

    state.blend = glIsEnabled(GL_BLEND);
    state.depth = glIsEnabled(GL_DEPTH_TEST);
    state.scissor = glIsEnabled(GL_SCISSOR_TEST);
    state.cull = glIsEnabled(GL_CULL_FACE);
    state.stencil = glIsEnabled(GL_STENCIL_TEST);
    glGetBooleanv(GL_COLOR_WRITEMASK, state.colorMask);
    return state;
}

void restoreState(GLState const& state) {
    restoreAttribute(0, state.position);
    restoreAttribute(1, state.texCoord);
    glBindBuffer(GL_ARRAY_BUFFER, static_cast<GLuint>(state.arrayBuffer));

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, static_cast<GLuint>(state.texture0));
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, static_cast<GLuint>(state.texture1));
    glActiveTexture(static_cast<GLenum>(state.activeTexture));

    glUseProgram(static_cast<GLuint>(state.program));

    if (state.blend == GL_TRUE) glEnable(GL_BLEND);
    else glDisable(GL_BLEND);
    if (state.depth == GL_TRUE) glEnable(GL_DEPTH_TEST);
    else glDisable(GL_DEPTH_TEST);
    if (state.scissor == GL_TRUE) glEnable(GL_SCISSOR_TEST);
    else glDisable(GL_SCISSOR_TEST);
    if (state.cull == GL_TRUE) glEnable(GL_CULL_FACE);
    else glDisable(GL_CULL_FACE);
    if (state.stencil == GL_TRUE) glEnable(GL_STENCIL_TEST);
    else glDisable(GL_STENCIL_TEST);
    glColorMask(state.colorMask[0], state.colorMask[1],
        state.colorMask[2], state.colorMask[3]);
}

void setFloat(GLuint program, char const* name, GLfloat value) {
    const GLint location = glGetUniformLocation(program, name);
    if (location >= 0) glUniform1f(location, value);
}

} // namespace
#endif

bool GLFullscreenRenderer::draw(
    GLShaderProgram const& program,
    unsigned int inputTexture,
    std::uint32_t width,
    std::uint32_t height,
    FullscreenPassSettings const& settings,
    unsigned int historyTexture,
    bool historyValid,
    float temporalStrength
) const {
#if defined(GEODE_IS_ANDROID)
    if (!program.valid() || inputTexture == 0 || width == 0 || height == 0) {
        return false;
    }

    // Triangle strip: clip-space position followed by normalized UV.
    static constexpr GLfloat vertices[] = {
        -1.0f, -1.0f, 0.0f, 0.0f,
         1.0f, -1.0f, 1.0f, 0.0f,
        -1.0f,  1.0f, 0.0f, 1.0f,
         1.0f,  1.0f, 1.0f, 1.0f
    };

    const GLState previous = captureState();

    glUseProgram(static_cast<GLuint>(program.id()));

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, static_cast<GLuint>(inputTexture));
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, static_cast<GLuint>(historyTexture));

    if (m_vertexBuffer &&
        glIsBuffer(static_cast<GLuint>(m_vertexBuffer)) != GL_TRUE) {
        m_vertexBuffer = 0;
        m_vertexBufferNeedsUpload = true;
    }
    if (!m_vertexBuffer) {
        GLuint buffer = 0;
        glGenBuffers(1, &buffer);
        m_vertexBuffer = buffer;
        m_vertexBufferNeedsUpload = true;
    }
    if (!m_vertexBuffer) {
        restoreState(previous);
        return false;
    }

    glBindBuffer(GL_ARRAY_BUFFER, static_cast<GLuint>(m_vertexBuffer));
    if (m_vertexBufferNeedsUpload) {
        glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);
        m_vertexBufferNeedsUpload = false;
    }
    glEnableVertexAttribArray(0);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE,
        4 * sizeof(GLfloat), reinterpret_cast<void const*>(0));
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE,
        4 * sizeof(GLfloat), reinterpret_cast<void const*>(2 * sizeof(GLfloat)));

    glDisable(GL_BLEND);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_SCISSOR_TEST);
    glDisable(GL_CULL_FACE);
    glDisable(GL_STENCIL_TEST);
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);

    const GLuint activeProgram = static_cast<GLuint>(program.id());
    GLint sampler = glGetUniformLocation(activeProgram, "u_texture");
    if (sampler >= 0) glUniform1i(sampler, 0);
    GLint historySampler = glGetUniformLocation(activeProgram, "u_history");
    if (historySampler >= 0) glUniform1i(historySampler, 1);
    GLint historyFlag = glGetUniformLocation(activeProgram, "u_historyValid");
    if (historyFlag >= 0) glUniform1f(historyFlag, historyValid ? 1.0f : 0.0f);
    setFloat(activeProgram, "u_temporalStrength", temporalStrength);

    const GLfloat texelX = 1.0f / static_cast<GLfloat>(width);
    const GLfloat texelY = 1.0f / static_cast<GLfloat>(height);
    const GLint texelSize = glGetUniformLocation(activeProgram, "u_texelSize");
    if (texelSize >= 0) glUniform2f(texelSize, texelX, texelY);

    setFloat(activeProgram, "u_enabled", settings.enabled ? 1.0f : 0.0f);
    setFloat(activeProgram, "u_bloomStrength", settings.bloomStrength);
    setFloat(activeProgram, "u_contrast", settings.contrast);
    setFloat(activeProgram, "u_saturation", settings.saturation);
    setFloat(activeProgram, "u_strength", settings.neuralStrength);

    glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);

    restoreState(previous);
    return true;
#else
    (void)program;
    (void)inputTexture;
    (void)width;
    (void)height;
    (void)settings;
    (void)historyTexture;
    (void)historyValid;
    (void)temporalStrength;
    return false;
#endif
}

} // namespace realdash
