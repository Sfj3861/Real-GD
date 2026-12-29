#include "SceneExtractor.hpp"
#include <algorithm>

namespace realdash {

void SceneExtractor::begin(std::uint32_t width, std::uint32_t height) {
    m_snapshot.clear();
    m_snapshot.width = width;
    m_snapshot.height = height;
    ++m_snapshot.generation;
    m_sequence = 0;
    m_collecting = width > 0 && height > 0;
}

bool SceneExtractor::submitSprite(std::uint32_t texture, std::int32_t layer,
    float const positions[8], float const uvs[8],
    float r, float g, float b, float a) {
    if (!m_collecting || !texture || !positions || !uvs) return false;

    SpriteDraw draw;
    draw.texture = texture;
    draw.layer = layer;
    draw.sequence = m_sequence++;

    for (int i = 0; i < 4; ++i) {
        draw.vertices[i] = {
            positions[i * 2], positions[i * 2 + 1],
            uvs[i * 2], uvs[i * 2 + 1],
            std::clamp(r, 0.0f, 1.0f),
            std::clamp(g, 0.0f, 1.0f),
            std::clamp(b, 0.0f, 1.0f),
            std::clamp(a, 0.0f, 1.0f)
        };
    }

    m_snapshot.sprites.emplace_back(draw);
    return true;
}

SceneSnapshot SceneExtractor::finish() {
    m_collecting = false;
    std::stable_sort(m_snapshot.sprites.begin(), m_snapshot.sprites.end(),
        [](SpriteDraw const& lhs, SpriteDraw const& rhs) {
            if (lhs.layer != rhs.layer) return lhs.layer < rhs.layer;
            return lhs.sequence < rhs.sequence;
        });
    return m_snapshot;
}

} // namespace realdash
