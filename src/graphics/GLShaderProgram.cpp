#include "GLShaderProgram.hpp"
#include <Geode/Geode.hpp>

#if defined(GEODE_IS_ANDROID)
#include <GLES2/gl2.h>
#include <vector>
#endif

namespace realdash {

#if defined(GEODE_IS_ANDROID)
static GLuint compileShader(GLenum type, std::string const& source) {
    GLuint shader = glCreateShader(type);
    if (!shader) return 0;

    auto const* text = source.c_str();
    GLint length = static_cast<GLint>(source.size());
    glShaderSource(shader, 1, &text, &length);
    glCompileShader(shader);

    GLint compiled = GL_FALSE;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &compiled);
    if (compiled == GL_TRUE) return shader;

    GLint logLength = 0;
    glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &logLength);
    std::vector<char> log(static_cast<size_t>(logLength > 1 ? logLength : 1));
    glGetShaderInfoLog(shader, logLength, nullptr, log.data());
    geode::log::error("RealDash shader compilation failed: {}", log.data());
    glDeleteShader(shader);
    return 0;
}
#endif

GLShaderProgram::~GLShaderProgram() {
    reset();
}

void GLShaderProgram::reset() {
#if defined(GEODE_IS_ANDROID)
    if (m_program) glDeleteProgram(static_cast<GLuint>(m_program));
#endif
    m_program = 0;
}

void GLShaderProgram::abandon() {
    m_program = 0;
}

bool GLShaderProgram::isUsable() const {
#if defined(GEODE_IS_ANDROID)
    return m_program != 0 && glIsProgram(static_cast<GLuint>(m_program)) == GL_TRUE;
#else
    return false;
#endif
}

bool GLShaderProgram::build(
    std::string const& vertexSource,
    std::string const& fragmentSource
) {
#if defined(GEODE_IS_ANDROID)
    reset();

    GLuint vertex = compileShader(GL_VERTEX_SHADER, vertexSource);
    if (!vertex) return false;

    GLuint fragment = compileShader(GL_FRAGMENT_SHADER, fragmentSource);
    if (!fragment) {
        glDeleteShader(vertex);
        return false;
    }

    GLuint program = glCreateProgram();
    if (!program) {
        glDeleteShader(vertex);
        glDeleteShader(fragment);
        return false;
    }

    glAttachShader(program, vertex);
    glAttachShader(program, fragment);
    glBindAttribLocation(program, 0, "a_position");
    glBindAttribLocation(program, 1, "a_texCoord");
    glLinkProgram(program);

    GLint linked = GL_FALSE;
    glGetProgramiv(program, GL_LINK_STATUS, &linked);

    glDeleteShader(vertex);
    glDeleteShader(fragment);

    if (linked != GL_TRUE) {
        GLint logLength = 0;
        glGetProgramiv(program, GL_INFO_LOG_LENGTH, &logLength);
        std::vector<char> log(static_cast<size_t>(logLength > 1 ? logLength : 1));
        glGetProgramInfoLog(program, logLength, nullptr, log.data());
        geode::log::error("RealDash shader link failed: {}", log.data());
        glDeleteProgram(program);
        return false;
    }

    m_program = program;
    return true;
#else
    (void)vertexSource;
    (void)fragmentSource;
    return false;
#endif
}

} // namespace realdash
