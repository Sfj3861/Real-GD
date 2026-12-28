#version 100
precision mediump float;

varying vec2 v_texCoord;
uniform sampler2D u_texture;
uniform vec2 u_texelSize;
uniform float u_bloomStrength;
uniform float u_contrast;
uniform float u_saturation;
uniform float u_enabled;

vec3 sampleScene(vec2 uv) {
    return texture2D(u_texture, clamp(uv, 0.0, 1.0)).rgb;
}

float luminance(vec3 color) {
    return dot(color, vec3(0.2126, 0.7152, 0.0722));
}

// A normalized filmic shoulder: keeps display white near white while
// compressing bright values more gently than a hard contrast operation.
vec3 filmicGrade(vec3 color) {
    vec3 x = max(color, vec3(0.0));
    vec3 mapped = (x * (2.51 * x + 0.03)) /
                  (x * (2.43 * x + 0.59) + 0.14);
    float whitePoint = (2.51 + 0.03) / (2.43 + 0.59 + 0.14);
    return clamp(mapped / whitePoint, 0.0, 1.0);
}

void main() {
    vec2 uv = v_texCoord;
    vec3 base = sampleScene(uv);

    // Four-neighbour sampling is shared by local clarity and the glow pass.
    vec3 north = sampleScene(uv + vec2(0.0, u_texelSize.y));
    vec3 south = sampleScene(uv - vec2(0.0, u_texelSize.y));
    vec3 east  = sampleScene(uv + vec2(u_texelSize.x, 0.0));
    vec3 west  = sampleScene(uv - vec2(u_texelSize.x, 0.0));
    vec3 localAverage = (north + south + east + west) * 0.25;

    // Filmic color grade with controlled contrast and saturation.
    float luma = luminance(base);
    vec3 color = mix(vec3(luma), base, u_saturation);
    color = (color - vec3(0.5)) * u_contrast + vec3(0.5);
    color = filmicGrade(color);

    // Subtle cool shadows and warm highlights create a cinematic color split.
    float gradedLuma = luminance(color);
    float shadowWeight = 1.0 - smoothstep(0.12, 0.62, gradedLuma);
    float highlightWeight = smoothstep(0.48, 0.92, gradedLuma);
    color += vec3(-0.012, 0.002, 0.018) * shadowWeight;
    color += vec3(0.022, 0.009, -0.010) * highlightWeight;

    // Fine local-contrast recovery; deliberately restrained to avoid halos.
    vec3 detail = base - localAverage;
    color += detail * 0.16;

    // Soft-thresholded glow from bright neighbouring pixels.
    vec3 brightN = max(north - vec3(0.68), vec3(0.0));
    vec3 brightS = max(south - vec3(0.68), vec3(0.0));
    vec3 brightE = max(east  - vec3(0.68), vec3(0.0));
    vec3 brightW = max(west  - vec3(0.68), vec3(0.0));
    vec3 glow = (brightN + brightS + brightE + brightW) * 0.25;
    color += glow * u_bloomStrength;

    // Gentle anamorphic-style edge falloff, corrected for screen aspect ratio.
    float aspect = u_texelSize.y / max(u_texelSize.x, 0.000001);
    vec2 centered = (uv - vec2(0.5)) * vec2(aspect, 1.0);
    float vignette = 1.0 - 0.14 * smoothstep(0.30, 0.82, length(centered));
    color *= vignette;

    vec3 result = clamp(color, 0.0, 1.0);
    gl_FragColor = vec4(mix(base, result, clamp(u_enabled, 0.0, 1.0)), 1.0);
}
