#version 100
precision highp float;

varying vec2 v_texCoord;
uniform sampler2D u_texture;
uniform vec2 u_texelSize;
uniform float u_strength;
uniform float u_enabled;

float luminance(vec3 c) {
    return dot(c, vec3(0.2126, 0.7152, 0.0722));
}

void main() {
    vec2 px = u_texelSize;
    vec3 c  = texture2D(u_texture, v_texCoord).rgb;
    vec3 n  = texture2D(u_texture, v_texCoord + vec2(0.0, px.y)).rgb;
    vec3 s  = texture2D(u_texture, v_texCoord - vec2(0.0, px.y)).rgb;
    vec3 e  = texture2D(u_texture, v_texCoord + vec2(px.x, 0.0)).rgb;
    vec3 w  = texture2D(u_texture, v_texCoord - vec2(px.x, 0.0)).rgb;
    vec3 ne = texture2D(u_texture, v_texCoord + px).rgb;
    vec3 nw = texture2D(u_texture, v_texCoord + vec2(-px.x, px.y)).rgb;
    vec3 se = texture2D(u_texture, v_texCoord + vec2(px.x, -px.y)).rgb;
    vec3 sw = texture2D(u_texture, v_texCoord - px).rgb;

    // Estimate local edge orientation from luminance gradients.
    float gx = abs(luminance(e) - luminance(w));
    float gy = abs(luminance(n) - luminance(s));
    float gd1 = abs(luminance(ne) - luminance(sw));
    float gd2 = abs(luminance(nw) - luminance(se));

    vec3 horizontal = (e + w) * 0.5;
    vec3 vertical = (n + s) * 0.5;
    vec3 diagonalA = (ne + sw) * 0.5;
    vec3 diagonalB = (nw + se) * 0.5;

    float minAxis = min(gx, gy);
    vec3 directional = gx < gy ? horizontal : vertical;
    float diagonalGradient = min(gd1, gd2);
    vec3 diagonal = gd1 < gd2 ? diagonalA : diagonalB;
    float diagonalWeight = clamp((minAxis - diagonalGradient) * 3.0, 0.0, 0.35);
    vec3 reconstructed = mix(directional, diagonal, diagonalWeight);

    // Reconstruct local detail while limiting ringing around hard edges.
    vec3 neighborhoodMin = min(c, min(min(n, s), min(e, w)));
    vec3 neighborhoodMax = max(c, max(max(n, s), max(e, w)));
    vec3 detail = c - reconstructed;

    float edgeStrength = clamp(max(max(gx, gy), max(gd1, gd2)) * 2.5, 0.0, 1.0);
    float flatRegion = 1.0 - edgeStrength;
    float adaptiveStrength = clamp(u_strength, 0.0, 1.5) *
        mix(0.55, 1.0, flatRegion);

    vec3 enhanced = c + detail * adaptiveStrength;
    enhanced = clamp(enhanced, neighborhoodMin - vec3(0.025),
                               neighborhoodMax + vec3(0.025));

    float amount = clamp(u_enabled, 0.0, 1.0);
    gl_FragColor = vec4(mix(c, enhanced, amount), 1.0);
}
