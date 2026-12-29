#version 330 core

// Every flake is one point, so this runs once for each flake

layout(location = 0) in vec3 vertexPosition;

out vec4 color;
out float cameraDistance;

uniform mat4 VP;
uniform vec3 cameraPos;
uniform float boxSize;
uniform float time;

uniform vec3 lightPosition;
uniform vec3 lightIntensity;
uniform vec3 moonIntensity;

uniform sampler2D gPosition;

void main() {

    // Some flakes fall faster than others, and the wind moves them to the side
    float speed = 0.8 + 0.6 * fract(vertexPosition.x);
    vec3 position = vertexPosition + vec3(0.4, -speed, 0.2) * time;
    position.x += 0.2 * sin(time + vertexPosition.y);
    position.z += 0.2 * cos(time + vertexPosition.y);

    // The box follows the camera. A flake that leaves the box comes back in on the other side
    position = cameraPos + mod(position - cameraPos, boxSize) - 0.5 * boxSize;
    cameraDistance = length(cameraPos - position);

    gl_Position = VP * vec4(position, 1.0);

    // Close flakes are bigger, all of them are about 2.5 cm wide
    gl_PointSize = 0.03 * textureSize(gPosition, 0).y / gl_Position.w;

    // The light of the lantern like in gbuffer.frag, and the light of the moon
    float dist = max(length(lightPosition - position), 0.4);
    float attenuation = 1.0 / (dist * dist);
    color.rgb = lightIntensity * attenuation + moonIntensity;

    // Hide the end of the box, and the flakes that are too close to the camera
    color.a = smoothstep(0.5, 1.5, cameraDistance) * (1.0 - smoothstep(0.3, 0.5, cameraDistance / boxSize));
}
