#version 330 core

// The shadow is from myscene.frag of Lab 3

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

uniform sampler2D rayTracedTex;
uniform bool rayTracing;

uniform sampler2D ssaoTex;
uniform int ambientOcclusion;

uniform float fogDensity;

float calculateShadow(vec4 fragPosLightSpace) {
    if (fragPosLightSpace.w <= 0.0) return 1.0;

    vec3 projCoords = fragPosLightSpace.xyz / fragPosLightSpace.w;

    projCoords = projCoords * 0.5 + 0.5;

    if (projCoords.z > 1.0 || projCoords.x < 0.0 || projCoords.x > 1.0 || projCoords.y < 0.0 || projCoords.y > 1.0) {
        return 1.0;
    }

    float currentDepth = projCoords.z;

    float shadow = 0.0;
    for (float x = -1.5; x <= 1.5; x += 1.0) {
        for (float y = -1.5; y <= 1.5; y += 1.0) {
            float existingDepth = texture(shadowMap, projCoords.xy + vec2(x, y) / 4096.0).r;
            shadow += (currentDepth >= existingDepth + 1e-3) ? 0.0 : 1.0;
        }
    }
    return shadow / 16.0;
}

vec4 sampleRayTraced(vec3 worldPosition, vec3 N, int radius) {
    ivec2 windowPixel = ivec2(gl_FragCoord.xy);
    vec4 result = vec4(0.0);
    float totalWeight = 0.0;

    for (int x = 1 - radius; x <= radius; x++) {
        for (int y = 1 - radius; y <= radius; y++) {
            ivec2 pixel = clamp(windowPixel / 2 + ivec2(x, y), ivec2(0), textureSize(rayTracedTex, 0) - 1);
            vec2 offset = abs(vec2(pixel * 2 - windowPixel)) / (2.0 * radius);
            float weight = max(1.0 - offset.x, 0.0) * max(1.0 - offset.y, 0.0); // The close ones count more

            vec3 position = texelFetch(gPosition, pixel * 2, 0).xyz;
            vec3 normal = texelFetch(gNormalMat, pixel * 2, 0).xyz;
            if (dot(normal, N) < 0.9 || abs(dot(position - worldPosition, N)) > 0.03) weight *= 0.001;

            result += texelFetch(rayTracedTex, pixel, 0) * weight;
            totalWeight += weight;
        }
    }
    return result / totalWeight;
}

void main() {

    vec3 color = texture(gAlbedo, uv).rgb;
    vec3 worldPosition = texture(gPosition, uv).xyz;
    vec3 N = texture(gNormalMat, uv).xyz;

    float cosTheta = max(dot(N, moonDirection), 0.0);
    float shadow = calculateShadow(lightSpaceMatrix * vec4(worldPosition, 1.0));
    vec3 moonLight = color * moonIntensity * cosTheta * shadow;

    vec3 ambient = color * vec3(0.04, 0.06, 0.11);
    if (ambientOcclusion != 0) ambient *= texture(ssaoTex, uv).r;

    vec3 lampLight = texture(gDirectHDR, uv).rgb;
    if (rayTracing && N != vec3(0.0)) lampLight *= sampleRayTraced(worldPosition, N, 4).a;

    vec3 linearColor = lampLight + moonLight + ambient;

    float reflectivity = texture(gNormalMat, uv).a;
    if (rayTracing && reflectivity > 0.0) linearColor = mix(linearColor, sampleRayTraced(worldPosition, N, 2).rgb, reflectivity);

    // The fog has the color of the sky, so the forest disappears before it ends. The distance is 0 in the sky
    vec3 fogColor = vec3(0.015, 0.031, 0.063);
    float visibility = exp(-pow(fogDensity * texture(gPosition, uv).w, 4.0));
    linearColor = mix(fogColor, linearColor, visibility);

    if(ambientOcclusion == 2) linearColor = vec3(texture(ssaoTex, uv).r);

    finalColor = linearColor;
}