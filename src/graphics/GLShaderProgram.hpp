#pragma once

#include <string>

namespace realdash {

// Small GLES shader-program owner. All methods must be called with the
// Geometry Dash OpenGL context current on the calling thread.
class GLShaderProgram {
public:
    GLShaderProgram() = default;
    ~GLShaderProgram();

    GLShaderProgram(GLShaderProgram const&) = delete;
    GLShaderProgram& operator=(GLShaderProgram const&) = delete;

    bool build(std::string const& vertexSource, std::string const& fragmentSource);
    void reset();
    unsigned int id() const { return m_program; }
    bool valid() const { return m_program != 0; }

private:
    unsigned int m_program = 0;
};

} // namespace realdash
