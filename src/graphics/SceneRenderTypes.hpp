#pragma once
#include <cstdint>
#include <vector>

namespace realdash {

struct SceneVertex {
    float x, y;
    float u, v;
    float r, g, b, a;
};

struct SpriteDraw {
    std::uint32_t texture = 0;
    std::int32_t layer = 0;
    std::uint64_t sequence = 0;
    SceneVertex vertices[4]{};
};

struct SceneSnapshot {
    std::uint32_t width = 0;
    std::uint32_t height = 0;
    std::uint64_t generation = 0;
    std::vector<SpriteDraw> sprites;
    void clear() { sprites.clear(); }
};

} // namespace realdash
