#version 330 core

layout (location = 0) out vec4 gPosition;
layout (location = 1) out vec4 gNormalMat;
layout (location = 2) out vec4 gDirectHDR;
layout (location = 3) out vec4 gAlbedo;

in vec2 uv;
in vec3 worldPosition;
in vec3 worldNormal;

uniform sampler2D textureSampler;
uniform bool useTexture;
uniform vec3 baseColor;             
uniform vec3 emissiveColor;         

uniform vec3 cameraPos;
uniform vec3 candleLightPos;
uniform vec3 candleIntensity;       
uniform float materialReflectivity; 

void main() {
    vec3 texSample = useTexture ? texture(textureSampler, uv).rgb : vec3(1.0);
    vec3 albedo = baseColor * texSample;

    vec3 N = (length(worldNormal) > 0.001)
        ? normalize(worldNormal)
        : normalize(cross(dFdx(worldPosition), dFdy(worldPosition)));

    float camDist = length(cameraPos - worldPosition);

    vec3 toCandle = candleLightPos - worldPosition;
    float dist = length(toCandle);
    vec3 L_candle = toCandle / max(dist, 0.0001);
    float attenuation = 1.0 / (1.0 + 0.12 * dist + 0.08 * dist * dist);
    float cosCandle = max(dot(N, L_candle), 0.0);

    vec3 candleRadiance = albedo * candleIntensity * cosCandle * attenuation + emissiveColor;

    gPosition  = vec4(worldPosition, camDist);
    gNormalMat = vec4(N, materialReflectivity);
    gDirectHDR = vec4(candleRadiance, 1.0);
    gAlbedo    = vec4(albedo, 1.0);
}