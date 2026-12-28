#version 100
precision mediump float;

varying vec2 v_texCoord;
uniform sampler2D u_texture;
uniform sampler2D u_history;
uniform vec2 u_texelSize;
uniform float u_historyValid;
uniform float u_temporalStrength;

float luminance(vec3 c) {
    return dot(c, vec3(0.2126, 0.7152, 0.0722));
}

void main() {
    vec2 uv = v_texCoord;
    vec3 current = texture2D(u_texture, uv).rgb;

    if (u_historyValid < 0.5 || u_temporalStrength <= 0.0) {
        gl_FragColor = vec4(current, 1.0);
        return;
    }

    vec3 previous = texture2D(u_history, uv).rgb;

    // Estimate local change between consecutive complete frames. Large
    // differences are treated as motion/cuts and rejected to avoid trails.
    float difference = length(current - previous);
    float motionGate = 1.0 - smoothstep(0.035, 0.20, difference);

    // Clamp history to the current 3x3 neighbourhood to limit ghosting around
    // moving edges while retaining temporal stability in unchanged regions.
    vec3 minCurrent = current;
    vec3 maxCurrent = current;
    for (int y = -1; y <= 1; ++y) {
        for (int x = -1; x <= 1; ++x) {
            vec2 offset = vec2(float(x), float(y)) * u_texelSize;
            vec3 sampleColor = texture2D(u_texture, clamp(uv + offset, 0.0, 1.0)).rgb;
            minCurrent = min(minCurrent, sampleColor);
            maxCurrent = max(maxCurrent, sampleColor);
        }
    }

    vec3 boundedHistory = clamp(previous, minCurrent, maxCurrent);
    float edgeActivity = abs(luminance(current) - luminance(boundedHistory));
    float stability = motionGate * (1.0 - smoothstep(0.08, 0.24, edgeActivity));
    float historyWeight = clamp(u_temporalStrength, 0.0, 0.35) * stability;

    vec3 result = mix(current, boundedHistory, historyWeight);
    gl_FragColor = vec4(clamp(result, 0.0, 1.0), 1.0);
}
