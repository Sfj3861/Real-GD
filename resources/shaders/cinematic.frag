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

void main() {
    vec3 base = sampleScene(v_texCoord);

    // Lightweight neighborhood glow approximation. This is a post-process
    // foundation, not physically based global illumination.
    vec3 glow = vec3(0.0);
    glow += sampleScene(v_texCoord + vec2( u_texelSize.x, 0.0));
    glow += sampleScene(v_texCoord + vec2(-u_texelSize.x, 0.0));
    glow += sampleScene(v_texCoord + vec2(0.0,  u_texelSize.y));
    glow += sampleScene(v_texCoord + vec2(0.0, -u_texelSize.y));
    glow *= 0.25;
    glow = max(glow - vec3(0.72), vec3(0.0));

    float luma = dot(base, vec3(0.2126, 0.7152, 0.0722));
    vec3 saturated = mix(vec3(luma), base, u_saturation);
    vec3 graded = (saturated - 0.5) * u_contrast + 0.5;
    vec3 enhanced = graded + glow * u_bloomStrength;

    gl_FragColor = vec4(mix(base, enhanced, clamp(u_enabled, 0.0, 1.0)), 1.0);
}
