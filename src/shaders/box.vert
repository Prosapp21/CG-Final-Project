#version 330 core

layout(location = 0) in vec3 vertexPosition;
layout(location = 1) in vec3 vertexColor;
layout(location = 2) in vec3 vertexNormal;

out vec3 color;
out vec3 worldPosition;
out vec3 worldNormal;
out vec4 FragPosLightSpace;

uniform mat4 MVP;
uniform mat4 Model;
uniform mat4 lightSpaceMatrix;

void main() {
    gl_Position =  MVP * vec4(vertexPosition, 1);
    
    color = vertexColor;

    worldPosition = vec3(Model * vec4(vertexPosition, 1.0));
    worldNormal = mat3(transpose(inverse(Model))) * vertexNormal;

    FragPosLightSpace = lightSpaceMatrix * Model * vec4(vertexPosition, 1.0);
}
