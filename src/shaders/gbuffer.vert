#version 330 core

// Adapted from myscene.vert of Lab 3

layout(location = 0) in vec3 vertexPosition;
layout(location = 1) in vec2 vertexUV;
layout(location = 2) in vec3 vertexNormal;

out vec2 uv;
out vec3 worldPosition;
out vec3 worldNormal;

uniform mat4 MVP;
uniform mat4 Model;

void main() {
    gl_Position = MVP * vec4(vertexPosition, 1);

    uv = vertexUV;
    worldPosition = vec3(Model * vec4(vertexPosition, 1.0));
    worldNormal = mat3(transpose(inverse(Model))) * vertexNormal;
}
