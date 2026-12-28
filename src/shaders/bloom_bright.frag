#version 330 core

// Keeps only the brightest light of the image, the rest becomes black

in vec2 uv;

out vec3 finalColor;

uniform sampler2D textureSampler;

void main() {

    // The metal next to the flame is thousands of times brighter than the rest, so the light has a limit
    vec3 color = min(texture(textureSampler, uv).rgb, vec3(30.0));

    float threshold = 3.0;
    float strength = 0.15;

    float brightness = max(color.r, max(color.g, color.b));
    finalColor = strength * color * max(brightness - threshold, 0.0) / max(brightness, threshold);
}
