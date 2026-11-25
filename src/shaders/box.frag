#version 330 core

in vec3 color;
in vec3 worldPosition;
in vec3 worldNormal;
in vec4 FragPosLightSpace;

out vec3 finalColor;

uniform vec3 lightPosition;
uniform vec3 lightIntensity;
uniform sampler2D shadowMap;

const float PI = 3.14159265359;

float calculateShadow(vec4 fragPosLightSpace) {
    if (fragPosLightSpace.w <= 0.0) return 1.0;

    vec3 projCoords = fragPosLightSpace.xyz / fragPosLightSpace.w;

    projCoords = projCoords * 0.5 + 0.5;

    if (projCoords.z > 1.0 ||
    projCoords.x < 0.0 || projCoords.x > 1.0 ||
    projCoords.y < 0.0 || projCoords.y > 1.0) {
        return 1.0;
    }

    float currentDepth = projCoords.z;
    float existingDepth = texture(shadowMap, projCoords.xy).r;

    return (currentDepth >= existingDepth + 1e-3) ? 0.2 : 1.0;
}

void main()
{
	vec3 L = normalize(lightPosition - worldPosition);
	vec3 N = normalize(worldNormal);

	float dist = length(lightPosition - worldPosition);
	float attenuation = 1.0 / (dist * dist);

	float cosTheta = max(dot(N, L), 0.0);
	float shadow = calculateShadow(FragPosLightSpace);

    vec3 linearColor = color * lightIntensity * cosTheta * attenuation * shadow;
	vec3 toneMapped = linearColor / (linearColor + vec3(1.0));

	finalColor = pow(toneMapped, vec3(1.0 / 2.2));
}