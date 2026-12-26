#version 330 core

// Shows the G-Buffer on screen: lantern light plus a constant moonlight ambient.
// Placeholder for the final composite (SSAO, ray tracing and bloom are not applied yet).

in vec2 uv;
out vec4 finalColor;

uniform sampler2D directHDR;
uniform sampler2D albedo;
uniform vec3 ambient;

void main() {
    vec3 color = texture(directHDR, uv).rgb + texture(albedo, uv).rgb * ambient;
    color = vec3(1.0) - exp(-color);        // tone mapping
    color = pow(color, vec3(1.0 / 2.2));    // gamma correction
    finalColor = vec4(color, 1.0);
}
