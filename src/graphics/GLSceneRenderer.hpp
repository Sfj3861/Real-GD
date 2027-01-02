#pragma once
#include "SceneRenderTypes.hpp"
#include <cstdint>

namespace realdash {

class GLSceneRenderer {
public:
    GLSceneRenderer() = default;
    ~GLSceneRenderer();
    GLSceneRenderer(GLSceneRenderer const&) = delete;
    GLSceneRenderer& operator=(GLSceneRenderer const&) = delete;

    bool initialize();
    bool draw(SceneSnapshot const& scene);
    void reset();
    void abandon();
    bool ready() const { return m_program != 0 && m_vertexBuffer != 0; }

private:
    std::uint32_t m_program = 0;
    std::uint32_t m_vertexBuffer = 0;
    std::int32_t m_position = -1;
    std::int32_t m_uv = -1;
    std::int32_t m_color = -1;
    std::int32_t m_sampler = -1;
    std::int32_t m_viewport = -1;
};

} // namespace realdash
