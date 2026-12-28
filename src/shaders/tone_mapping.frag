#version 330 core

// The tone mapping and gamma correction are from myscene.frag of Lab 3

in vec2 uv;

out vec3 finalColor;

uniform sampler2D textureSampler;

void main() {

    vec3 linearColor = texture(textureSampler, uv).rgb;

    vec3 toneMapped = linearColor / (linearColor + vec3(1.0));

    finalColor = pow(toneMapped, vec3(1.0 / 2.2));
}
