#version 330 core

// The Gaussian blur of bloom_blur.frag, but without the pixels that are on another surface

in vec2 uv;

out float finalColor;

uniform sampler2D textureSampler;
uniform sampler2D gPosition;
uniform sampler2D gNormalMat;
uniform vec2 direction;

void main() {

    vec2 pixelSize = 1.0 / vec2(textureSize(textureSampler, 0));
    vec3 worldPosition = texture(gPosition, uv).xyz;
    vec3 N = texture(gNormalMat, uv).xyz;

    float sum = 0.0;
    float totalWeight = 0.0;
    for (int i = -4; i <= 4; i++) {
        vec2 neighbour = uv + float(i) * direction * pixelSize;
        float weight = exp(-float(i * i) / 8.0);
        if (abs(dot(texture(gPosition, neighbour).xyz - worldPosition, N)) > 0.05) weight = 0.0;

        sum += weight * texture(textureSampler, neighbour).r;
        totalWeight += weight;
    }
    finalColor = sum / totalWeight;
}
