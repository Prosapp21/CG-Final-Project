#version 330 core

in vec4 color;
in float cameraDistance;

out vec4 finalColor;

uniform sampler2D gPosition;

void main() {

    // The flake is behind a tree or the character. The distance is 0 in the sky
    float sceneDistance = texelFetch(gPosition, ivec2(gl_FragCoord.xy), 0).w;
    if (sceneDistance > 0.0 && sceneDistance < cameraDistance) discard;

    // Make the square point round and soft
    float radius = 2.0 * length(gl_PointCoord - vec2(0.5));
    finalColor = vec4(color.rgb, color.a * (1.0 - smoothstep(0.2, 1.0, radius)));
}
