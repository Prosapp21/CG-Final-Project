#version 330 core

// The tone mapping and gamma correction are from myscene.frag of Lab 3

in vec2 uv;

out vec3 finalColor;

uniform sampler2D gDirectHDR;
uniform sampler2D gAlbedo;

void main() {

    vec3 color = texture(gAlbedo, uv).rgb;

    // Ambient light: a little cold light, so that the forest stays visible in the dark
    vec3 ambient = color * vec3(0.04, 0.06, 0.11);

    vec3 linearColor = texture(gDirectHDR, uv).rgb + ambient;
    vec3 toneMapped = linearColor / (linearColor + vec3(1.0));

    finalColor = pow(toneMapped, vec3(1.0 / 2.2));
}
