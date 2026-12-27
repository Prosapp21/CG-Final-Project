#version 330 core

// Adapted from myscene.frag of Lab 3

in vec2 uv;
in vec3 worldPosition;
in vec3 worldNormal;

// The four textures of the G-Buffer
layout(location = 0) out vec4 gPosition;
layout(location = 1) out vec4 gNormalMat;
layout(location = 2) out vec4 gDirectHDR;
layout(location = 3) out vec4 gAlbedo;

uniform sampler2D textureSampler;
uniform bool useTexture;
uniform vec3 baseColor;
uniform vec3 emissiveColor;
uniform float materialReflectivity;

uniform vec3 cameraPos;
uniform vec3 lightPosition;
uniform vec3 lightIntensity;

void main() {

    vec3 color = baseColor;
    if (useTexture) color = baseColor * texture(textureSampler, uv).rgb;
    vec3 L = normalize(lightPosition - worldPosition);
    vec3 N = normalize(worldNormal);

    float dist = length(lightPosition - worldPosition);
    float attenuation = 1.0 / (dist * dist);

    float cosTheta = max(dot(N, L), 0.0);

    vec3 linearColor = color * lightIntensity * cosTheta * attenuation;

    // Tone mapping and gamma correction come later, in composite.frag
    gPosition = vec4(worldPosition, length(cameraPos - worldPosition));
    gNormalMat = vec4(N, materialReflectivity);
    gDirectHDR = vec4(linearColor + emissiveColor, 1.0);
    gAlbedo = vec4(color, 1.0);
}
