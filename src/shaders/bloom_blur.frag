#version 330 core

// Gaussian blur in one direction. A horizontal blur and then a vertical one make a round blur

in vec2 uv;

out vec3 finalColor;

uniform sampler2D textureSampler;
uniform vec2 direction;

void main() {

    vec2 pixelSize = 1.0 / vec2(textureSize(textureSampler, 0));

    vec3 sum = vec3(0.0);
    float totalWeight = 0.0;
    for (int i = -4; i <= 4; i++) {
        float weight = exp(-float(i * i) / 8.0); // exp(-x*x / (2*sigma*sigma)) with sigma = 2
        sum += weight * texture(textureSampler, uv + float(i) * direction * pixelSize).rgb;
        totalWeight += weight;
    }
    finalColor = sum / totalWeight;
}
