#pragma once

#include <string>

namespace realdash {

class GLShaderProgram {
public:
    GLShaderProgram() = default;
    ~GLShaderProgram();

    GLShaderProgram(GLShaderProgram const&) = delete;
    GLShaderProgram& operator=(GLShaderProgram const&) = delete;

    bool build(std::string const& vertexSource, std::string const& fragmentSource);
    void reset();
    // Drop stale names without issuing GL calls (used after EGL context loss).
    void abandon();
    bool isUsable() const;
    unsigned int id() const { return m_program; }
    bool valid() const { return m_program != 0; }

private:
    unsigned int m_program = 0;
};

} // namespace realdash
