#version 100
precision mediump float;

varying vec2 v_texCoord;
uniform sampler2D u_texture;
uniform vec2 u_texelSize;
uniform float u_strength;
uniform float u_enabled;

void main() {
    vec3 center = texture2D(u_texture, v_texCoord).rgb;
    vec3 north = texture2D(u_texture, v_texCoord + vec2(0.0, u_texelSize.y)).rgb;
    vec3 south = texture2D(u_texture, v_texCoord - vec2(0.0, u_texelSize.y)).rgb;
    vec3 east  = texture2D(u_texture, v_texCoord + vec2(u_texelSize.x, 0.0)).rgb;
    vec3 west  = texture2D(u_texture, v_texCoord - vec2(u_texelSize.x, 0.0)).rgb;

    // Edge-aware local contrast approximation. This is deterministic GLSL,
    // not a neural network and not an implementation of NVIDIA DLSS.
    vec3 localAverage = (north + south + east + west) * 0.25;
    vec3 detail = center - localAverage;
    vec3 sharpened = clamp(center + detail * u_strength, 0.0, 1.0);

    gl_FragColor = vec4(mix(center, sharpened, clamp(u_enabled, 0.0, 1.0)), 1.0);
}
