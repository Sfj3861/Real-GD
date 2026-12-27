#include "GLCapabilities.hpp"

#if defined(GEODE_IS_ANDROID)
#include <GLES2/gl2.h>
#endif

namespace realdash {

static std::string safeGLString(unsigned int name) {
#if defined(GEODE_IS_ANDROID)
    auto value = glGetString(name);
    return value ? reinterpret_cast<char const*>(value) : std::string{};
#else
    (void)name;
    return {};
#endif
}

GLCapabilities GLCapabilities::detect() {
    GLCapabilities caps;
#if defined(GEODE_IS_ANDROID)
    // Call only while Geometry Dash's OpenGL context is current.
    caps.vendor = safeGLString(GL_VENDOR);
    caps.renderer = safeGLString(GL_RENDERER);
    caps.version = safeGLString(GL_VERSION);
    caps.shadingLanguage = safeGLString(GL_SHADING_LANGUAGE_VERSION);
    caps.contextAvailable = !caps.version.empty();

    const auto& version = caps.version;
    caps.supportsES3 =
        version.find("OpenGL ES 3") != std::string::npos ||
        version.find("OpenGL ES 3.") != std::string::npos;

    // GLES 2.0 guarantees NPOT textures only with clamp-to-edge and no mipmaps.
    // Keep this conservative until extension enumeration is implemented.
    caps.supportsNPOT = caps.supportsES3;
    caps.supportsFloatTextures = false;
#endif
    return caps;
}

std::string GLCapabilities::summary() const {
    if (!contextAvailable) return "OpenGL context not available";
    return "Vendor: " + vendor + " | Renderer: " + renderer +
        " | Version: " + version + " | GLSL: " + shadingLanguage;
}

} // namespace realdash
