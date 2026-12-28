#version 330 core

// Adapted from box.frag of Lab 2

in vec3 color;
in vec2 uv;

layout (location = 0) out vec4 gPosition;
layout (location = 1) out vec4 gNormalMat;
layout (location = 2) out vec4 gDirectHDR;
layout (location = 3) out vec4 gAlbedo;

uniform sampler2D textureSampler;

void main() {

    vec3 skyColor = color * texture(textureSampler, uv).rgb;

    // The texture stores the square root of the light, so that the moon can be much brighter than the night
    skyColor = 8.0 * skyColor * skyColor;

    gPosition = vec4(0.0);
    gNormalMat = vec4(0.0);
    gDirectHDR = vec4(skyColor, 1.0);
    gAlbedo = vec4(0.0);
}
