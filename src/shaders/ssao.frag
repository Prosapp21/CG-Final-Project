#version 330 core

// Ambient occlusion: the part of the ambient light that is not blocked by the surfaces around each pixel.
// It only knows the surfaces that the camera sees, the ones in the G-Buffer

in vec2 uv;

out float finalColor;

uniform sampler2D gPosition;
uniform sampler2D gNormalMat;
uniform mat4 projectionMatrix;

const float PI = 3.14159265359;

void main() {

    vec4 position = texture(gPosition, uv); // w is the distance to the camera, 0 in the sky
    vec3 N = texture(gNormalMat, uv).xyz;

    if (position.w == 0.0) {
        finalColor = 1.0;
        return;
    }

    // Search 1 meter around the pixel, which is smaller on the screen when it is far away
    float radius = 1.0;
    vec2 screenRadius = radius * vec2(projectionMatrix[0][0], projectionMatrix[1][1]) / (2.0 * position.w);

    // The 16 pixels of each 4x4 block start at a different angle, the blur takes their average
    ivec2 pixel = ivec2(gl_FragCoord.xy) % 4;
    float startAngle = 2.0 * PI * float(pixel.x * 4 + pixel.y) / 16.0;

    float occlusion = 0.0;
    for (int i = 0; i < 32; i++) {
        // The samples are on a spiral, 2.4 is the golden angle
        float angle = startAngle + 2.4 * float(i);
        vec2 offset = vec2(cos(angle), sin(angle)) * (float(i) + 0.5) / 32.0;
        vec4 neighbour = texture(gPosition, uv + offset * screenRadius);
        if (neighbour.w == 0.0) continue;

        vec3 direction = neighbour.xyz - position.xyz;
        float dist = length(direction);
        float cosTheta = dot(N, direction) / (dist + 0.001);

        // A neighbour above the surface blocks light, and less when it is further away
        occlusion += max(cosTheta - 0.2, 0.0) * max(1.0 - dist / radius, 0.0);
    }

    float strength = 15.0;
    finalColor = max(1.0 - strength * occlusion / 32.0, 0.0);
}
