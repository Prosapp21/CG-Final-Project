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
    GLuint mvpMatrixID, modelMatrixID, textureSamplerID, useTextureID, baseColorID, emissiveColorID, materialReflectivityID, programID;
    tinygltf::Model model;

    // World / Hand attachment transform controls
    glm::vec3 position = glm::vec3(0.0f);
    glm::vec3 scale = glm::vec3(1.0f);
    glm::vec3 rotationDeg = glm::vec3(0.0f);

    // Local offset from the character's RightHand bone to the lantern's top handle ring
    glm::vec3 handOffset = glm::vec3(0.0f, -0.18f, 0.05f);
    glm::vec3 handRotationDeg = glm::vec3(0.0f, 0.0f, 0.0f);
    glm::vec3 flameLocalOffset = glm::vec3(0.0f, 0.0f, 0.0f);

    // HDR flame emission (> 1.0 triggers the Q2 Bloom pass)
    glm::vec3 flameEmissiveColor = glm::vec3(14.0f, 7.0f, 2.0f);
    float reflectivity = 0.0f;

    struct PrimitiveObject {
        GLuint vao;
        std::map<int, GLuint> vbos;
        GLuint textureID; // FIXED: Saving texture ID
        bool hasTexture = false;
        glm::vec3 baseColorFactor = glm::vec3(1.0f);
        float alpha = 1.0f;
        glm::vec3 emissiveColor = glm::vec3(0.0f);
        bool isFlame = false;
        bool isGlass = false;
        glm::vec3 localCenter = glm::vec3(0.0f);
    };
    std::vector<PrimitiveObject> primitiveObjects;

    // Maps each glTF mesh index to its starting index inside primitiveObjects
    std::map<int, size_t> meshPrimitiveOffsets;

    bool loadModel(tinygltf::Model &model, const char *filename);
    bool initialize(const char* filepath, GLuint gBufferProgramID);
    glm::mat4 getNodeTransform(const tinygltf::Node &node) const;
    void bindMesh(std::vector<PrimitiveObject> &primitiveObjects, tinygltf::Model &model, tinygltf::Mesh &mesh, int meshIndex);
    void bindModelNodes(std::vector<PrimitiveObject> &primitiveObjects, tinygltf::Model &model, tinygltf::Node &node);
    std::vector<PrimitiveObject> bindModel(tinygltf::Model &model);
    void drawMesh(const std::vector<PrimitiveObject> &primitiveObjects, tinygltf::Model &model, tinygltf::Mesh &mesh, int meshIndex, glm::mat4 vpMatrix, glm::mat4 modelMatrix, bool glassPass);
    void drawModelNodes(const std::vector<PrimitiveObject>& primitiveObjects, tinygltf::Model &model, tinygltf::Node &node, glm::mat4 vpMatrix, glm::mat4 parentMatrix, bool glassPass);

    // Computes the world-space Model matrix when held in the character's hand
    glm::mat4 computeHandAttachedMatrix(const glm::mat4 &handWorldTransform) const;

    // Returns the world-space position of the lantern/candle flame for lighting & ray tracing
    glm::vec3 getFlameWorldPosition(const glm::mat4 &propModelMatrix) const;

    // Manual override if you want to boost or tint a specific primitive's flame emission
    void setPrimitiveEmissive(int primitiveIndex, glm::vec3 emissive);

    // Renders opaque parts (metal frame, base, glowing flame) into the G-Buffer
    void render(glm::mat4 vpMatrix, glm::mat4 customModelMatrix);
    void render(glm::mat4 vpMatrix);

    // Optional forward pass for translucent glass globes so the inner flame remains visible
    void renderGlass(glm::mat4 vpMatrix, glm::mat4 customModelMatrix);

    void cleanup();
};