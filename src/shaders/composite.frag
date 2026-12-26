#version 330 core

// Puts the picture on screen: the lantern light from the G-Buffer plus a little cold night light.
// Ambient occlusion, bloom and the ray-traced effects will be added here.

in vec2 uv;
out vec3 finalColor;

uniform sampler2D gDirectHDR;
uniform sampler2D gAlbedo;

void main() {
	vec3 directHDR = texture(gDirectHDR, uv).rgb;
	vec3 albedo = texture(gAlbedo, uv).rgb;

	// Cold night light, so the dark forest stays visible outside the lantern light
	vec3 v = directHDR + albedo * vec3(0.04, 0.06, 0.11);

	// Tone mapping
	v = v / (1.0 + v);

	// Gamma correction
	finalColor = pow(v, vec3(1.0 / 2.2));
}
