#pragma once

#include <glad/gl.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <tiny_gltf.h>
#include <render/shader.h>

#include <vector>
#include <map>
#include <string>
#include <iostream>

#define BUFFER_OFFSET(i) ((char *)NULL + (i))

struct CustomModel {
    // Place of the model in the world, the same variables as Box in Lab 3
    glm::vec3 position = glm::vec3(0.0f);
    glm::vec3 scale = glm::vec3(1.0f);
    float rotationY = 0.0f;

    // Center of the flame inside the lantern model, this is where the light comes from
    glm::vec3 flamePosition = glm::vec3(0.006f, -0.031f, 0.0f);

    GLuint mvpMatrixID, modelMatrixID, lightPositionID, lightIntensityID, cameraPosID, useTextureID, baseColorID, emissiveColorID, materialReflectivityID, programID;
    tinygltf::Model model;

    struct PrimitiveObject {
        GLuint vao;
        std::map<int, GLuint> vbos;
        GLuint textureID;
    };
    std::vector<PrimitiveObject> primitiveObjects;

    bool loadModel(tinygltf::Model &model, const char *filename);
    void initialize(const char* filepath);
    void bindMesh(std::vector<PrimitiveObject> &primitiveObjects, tinygltf::Model &model, tinygltf::Mesh &mesh);
    void bindModelNodes(std::vector<PrimitiveObject> &primitiveObjects, tinygltf::Model &model, tinygltf::Node &node);
    std::vector<PrimitiveObject> bindModel(tinygltf::Model &model);
    void drawMesh(const std::vector<PrimitiveObject> &primitiveObjects, tinygltf::Model &model, tinygltf::Mesh &mesh, int meshIndex);
    void drawModelNodes(const std::vector<PrimitiveObject>& primitiveObjects, tinygltf::Model &model, tinygltf::Node &node);
    glm::mat4 getModelMatrix() const;
    glm::vec3 getFlameWorldPosition() const;
    void render(glm::mat4 vpMatrix);
    void cleanup();
};
