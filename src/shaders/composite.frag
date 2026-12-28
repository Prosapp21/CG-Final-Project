#version 330 core

// The shadow, the tone mapping and the gamma correction are from myscene.frag of Lab 3

in vec2 uv;

out vec3 finalColor;

uniform sampler2D gDirectHDR;
uniform sampler2D gAlbedo;
uniform sampler2D gPosition;
uniform sampler2D gNormalMat;

uniform sampler2D shadowMap;
uniform mat4 lightSpaceMatrix;
uniform vec3 moonDirection;
uniform vec3 moonIntensity;

float calculateShadow(vec4 fragPosLightSpace) {
    if (fragPosLightSpace.w <= 0.0) return 1.0;

    vec3 projCoords = fragPosLightSpace.xyz / fragPosLightSpace.w;

    projCoords = projCoords * 0.5 + 0.5;

    if (projCoords.z > 1.0 || projCoords.x < 0.0 || projCoords.x > 1.0 || projCoords.y < 0.0 || projCoords.y > 1.0) {
        return 1.0;
    }

    float currentDepth = projCoords.z;

    // Average of the 16 texels around this point, so that the edge of the shadow is soft
    float shadow = 0.0;
    for (float x = -1.5; x <= 1.5; x += 1.0) {
        for (float y = -1.5; y <= 1.5; y += 1.0) {
            float existingDepth = texture(shadowMap, projCoords.xy + vec2(x, y) / 4096.0).r;
            shadow += (currentDepth >= existingDepth + 1e-3) ? 0.0 : 1.0;
        }
    }
    return shadow / 16.0;
}

void main() {

    vec3 color = texture(gAlbedo, uv).rgb;
    vec3 worldPosition = texture(gPosition, uv).xyz;
    vec3 N = texture(gNormalMat, uv).xyz;

    // Moonlight, it has no attenuation because the moon is far away
    float cosTheta = max(dot(N, moonDirection), 0.0);
    float shadow = calculateShadow(lightSpaceMatrix * vec4(worldPosition, 1.0));
    vec3 moonLight = color * moonIntensity * cosTheta * shadow;

    vec3 ambient = color * vec3(0.04, 0.06, 0.11);

    vec3 linearColor = texture(gDirectHDR, uv).rgb + moonLight + ambient;
    vec3 toneMapped = linearColor / (linearColor + vec3(1.0));

    finalColor = pow(toneMapped, vec3(1.0 / 2.2));
}
