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

float chroma(vec3 color) {
    float hi = max(max(color.r, color.g), color.b);
    float lo = min(min(color.r, color.g), color.b);
    return hi - lo;
}

vec3 filmicGrade(vec3 color) {
    vec3 x = max(color, vec3(0.0));
    vec3 mapped = (x * (1.0 + 0.15 * x)) / (1.0 + 0.30 * x);
    float whitePoint = 1.15 / 1.30;
    return clamp(mapped / whitePoint, 0.0, 1.0);
}

void main() {
    vec2 uv = v_texCoord;
    vec3 base = sampleScene(uv);

    vec3 north = sampleScene(uv + vec2(0.0, u_texelSize.y));
    vec3 south = sampleScene(uv - vec2(0.0, u_texelSize.y));
    vec3 east  = sampleScene(uv + vec2(u_texelSize.x, 0.0));
    vec3 west  = sampleScene(uv - vec2(u_texelSize.x, 0.0));
    vec3 localAverage = (north + south + east + west) * 0.25;

    // Extract content features directly from this frame.
    float centerLuma = luminance(base);
    float northLuma = luminance(north);
    float southLuma = luminance(south);
    float eastLuma = luminance(east);
    float westLuma = luminance(west);
    float localMeanLuma = (northLuma + southLuma + eastLuma + westLuma) * 0.25;
    float localMinLuma = min(min(northLuma, southLuma), min(eastLuma, westLuma));
    float localMaxLuma = max(max(northLuma, southLuma), max(eastLuma, westLuma));
    float edgeEnergy = abs(centerLuma - localMeanLuma);
    float localRange = localMaxLuma - localMinLuma;
    float structure = smoothstep(0.012, 0.15, edgeEnergy + localRange * 0.35);
    float colorfulness = smoothstep(0.08, 0.42, chroma(base));
    float highlight = smoothstep(0.58, 0.94, centerLuma);
    float shadow = 1.0 - smoothstep(0.08, 0.48, centerLuma);

    // Decide how strongly to enhance each pixel from its measured content.
    // Highly structured edges receive restrained detail/contrast to avoid halos.
    float adaptiveContrast = mix(
        u_contrast,
        1.0 + (u_contrast - 1.0) * 0.45,
        structure
    );
    float adaptiveSaturation = mix(
        u_saturation,
        1.0 + (u_saturation - 1.0) * 0.30,
        colorfulness
    );

    vec3 color = mix(vec3(centerLuma), base, adaptiveSaturation);
    color = (color - vec3(0.5)) * adaptiveContrast + vec3(0.5);
    color = filmicGrade(color);

    float gradedLuma = luminance(color);
    float shadowWeight = shadow * (1.0 - smoothstep(0.20, 0.62, gradedLuma));
    float highlightWeight = highlight * smoothstep(0.42, 0.92, gradedLuma);
    color += vec3(-0.012, 0.002, 0.018) * shadowWeight;
    color += vec3(0.022, 0.009, -0.010) * highlightWeight;

    // Local detail is content-aware: stronger in smooth regions, gentler on edges.
    float detailStrength = mix(0.25, 0.09, structure);
    vec3 detail = base - localAverage;
    color += detail * detailStrength;

    // Bloom reacts to measured highlight energy and is suppressed around hard edges.
    vec3 brightN = max(north - vec3(0.68), vec3(0.0));
    vec3 brightS = max(south - vec3(0.68), vec3(0.0));
    vec3 brightE = max(east  - vec3(0.68), vec3(0.0));
    vec3 brightW = max(west  - vec3(0.68), vec3(0.0));
    vec3 glow = (brightN + brightS + brightE + brightW) * 0.25;
    float bloomDecision = highlight * (1.0 - structure * 0.45);
    color += glow * u_bloomStrength * bloomDecision;

    // Keep the existing subtle screen-space falloff.
    float aspect = u_texelSize.y / max(u_texelSize.x, 0.000001);
    vec2 centered = (uv - vec2(0.5)) * vec2(aspect, 1.0);
    float vignette = 1.0 - 0.14 * smoothstep(0.30, 0.82, length(centered));
    color *= vignette;

    vec3 result = clamp(color, 0.0, 1.0);
    gl_FragColor = vec4(mix(base, result, clamp(u_enabled, 0.0, 1.0)), 1.0);
}
