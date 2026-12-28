#pragma once

#include <glad/gl.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include <tiny_gltf.h>
#include <render/shader.h>

#include <vector>
#include <map>
#include <utility>
#include <iostream>

// Loads a texture and sets it to repeat (GL_REPEAT) for tiling across large building surfaces
GLuint LoadTextureTileBox(const char *texture_file_path);

// Loads a texture and clamps it (GL_CLAMP_TO_EDGE) to prevent visible seams in the skybox
GLuint LoadTextureSkybox(const char *texture_file_path);

// -------------------
// GEOMETRY STRUCTURES
// -------------------

// Standard cubic building utilizing predefined canonical vertex, color, and UV arrays
struct Building {
    glm::vec3 position;
    glm::vec3 scale;
    float rotationY = 0.0f;
    glm::vec3 baseColor = glm::vec3(1.0f);
    glm::vec3 emissiveColor = glm::vec3(0.0f);
    float reflectivity = 0.0f;
    bool useTexture = true;

    GLfloat vertex_buffer_data[72] = {
        -1.0f, -1.0f, 1.0f, 1.0f, -1.0f, 1.0f, 1.0f, 1.0f, 1.0f, -1.0f, 1.0f, 1.0f,    // Front
        1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, 1.0f, -1.0f, 1.0f, 1.0f, -1.0f,  // Back
        -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, 1.0f, -1.0f, 1.0f, 1.0f, -1.0f, 1.0f, -1.0f,  // Left
        1.0f, -1.0f, 1.0f, 1.0f, -1.0f, -1.0f, 1.0f, 1.0f, -1.0f, 1.0f, 1.0f, 1.0f,    // Right
        -1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, -1.0f, -1.0f, 1.0f, -1.0f,    // Top
        -1.0f, -1.0f, -1.0f, 1.0f, -1.0f, -1.0f, 1.0f, -1.0f, 1.0f, -1.0f, -1.0f, 1.0f   // Bottom
    };

    GLfloat color_buffer_data[72];

    GLfloat normal_buffer_data[72] = {
         0.0f,  0.0f,  1.0f,   0.0f,  0.0f,  1.0f,   0.0f,  0.0f,  1.0f,   0.0f,  0.0f,  1.0f, // Front
         0.0f,  0.0f, -1.0f,   0.0f,  0.0f, -1.0f,   0.0f,  0.0f, -1.0f,   0.0f,  0.0f, -1.0f, // Back
        -1.0f,  0.0f,  0.0f,  -1.0f,  0.0f,  0.0f,  -1.0f,  0.0f,  0.0f,  -1.0f,  0.0f,  0.0f, // Left
         1.0f,  0.0f,  0.0f,   1.0f,  0.0f,  0.0f,   1.0f,  0.0f,  0.0f,   1.0f,  0.0f,  0.0f, // Right
         0.0f,  1.0f,  0.0f,   0.0f,  1.0f,  0.0f,   0.0f,  1.0f,  0.0f,   0.0f,  1.0f,  0.0f, // Top
         0.0f, -1.0f,  0.0f,   0.0f, -1.0f,  0.0f,   0.0f, -1.0f,  0.0f,   0.0f, -1.0f,  0.0f  // Bottom
    };

    GLfloat uv_buffer_data[48] = {
        0.0f, 1.0f, 1.0f, 1.0f, 1.0f, 0.0f, 0.0f, 0.0f, // Front
        0.0f, 1.0f, 1.0f, 1.0f, 1.0f, 0.0f, 0.0f, 0.0f, // Back
        0.0f, 1.0f, 1.0f, 1.0f, 1.0f, 0.0f, 0.0f, 0.0f, // Left
        0.0f, 1.0f, 1.0f, 1.0f, 1.0f, 0.0f, 0.0f, 0.0f, // Right
        0.0f, 1.0f, 1.0f, 1.0f, 1.0f, 0.0f, 0.0f, 0.0f, // Top
        0.0f, 1.0f, 1.0f, 1.0f, 1.0f, 0.0f, 0.0f, 0.0f  // Bottom
    };

    GLuint index_buffer_data[36] = {
        0, 1, 2, 0, 2, 3,       // Front
        4, 5, 6, 4, 6, 7,       // Back
        8, 9, 10, 8, 10, 11,    // Left
        12, 13, 14, 12, 14, 15, // Right
        16, 17, 18, 16, 18, 19, // Top
        20, 21, 22, 20, 22, 23  // Bottom
    };

    GLuint vertexArrayID, vertexBufferID, indexBufferID, colorBufferID, uvBufferID, normalBufferID;
    GLuint facadeTextureID, roofTextureID;
    GLuint mvpMatrixID, modelMatrixID, textureSamplerID, useTextureID, baseColorID, emissiveColorID, materialReflectivityID, programID;

    void initialize(glm::vec3 position, glm::vec3 scale, GLuint loadedFacadeTex, GLuint loadedRoofTex, GLuint loadedProgramID, float uvScaleU = 1.0f, float uvScaleV = 5.0f);
    void render(glm::mat4 cameraMatrix);
    void cleanup();
};

// Procedurally generated cylindrical building with distinct facade and roof textures
struct TubeBuilding {
    glm::vec3 position;
    glm::vec3 scale;
    float rotationY = 0.0f;
    glm::vec3 baseColor = glm::vec3(1.0f);
    glm::vec3 emissiveColor = glm::vec3(0.0f);
    float reflectivity = 0.0f;
    bool useTexture = true;

    GLuint vertexArrayID, vertexBufferID, indexBufferID, colorBufferID, uvBufferID, normalBufferID;
    GLuint facadeTextureID, roofTextureID;
    GLuint mvpMatrixID, modelMatrixID, textureSamplerID, useTextureID, baseColorID, emissiveColorID, materialReflectivityID, programID;
    int numSideIndices, numTopIndices;

    void initialize(glm::vec3 pos, glm::vec3 sc, GLuint facadeTex, GLuint roofTex, GLuint prog, float uvScaleU = 1.0f, float uvScaleV = 5.0f);
    void render(glm::mat4 cameraMatrix);
    void cleanup();
};

// Generate cylinder (with top and bottom caps) used for trees and fountain structures
struct Tube {
    glm::vec3 position;
    glm::vec3 scale;
    float rotationY = 0.0f;
    glm::vec3 baseColor = glm::vec3(1.0f);
    glm::vec3 emissiveColor = glm::vec3(0.0f);
    float reflectivity = 0.0f;
    bool useTexture = true;

    GLuint vertexArrayID, vertexBufferID, indexBufferID, colorBufferID, uvBufferID, normalBufferID, textureID;
    GLuint mvpMatrixID, modelMatrixID, textureSamplerID, useTextureID, baseColorID, emissiveColorID, materialReflectivityID, programID;
    int numIndices;

    void initialize(glm::vec3 pos, glm::vec3 sc, GLuint tex, GLuint prog, glm::vec3 color = glm::vec3(0.4f, 0.25f, 0.1f));
    void render(glm::mat4 cameraMatrix);
    void cleanup();
};

// Generate pyramid used for tree tops
struct Pyramid {
    glm::vec3 position;
    glm::vec3 scale;
    float rotationY = 0.0f;
    glm::vec3 baseColor = glm::vec3(1.0f);
    glm::vec3 emissiveColor = glm::vec3(0.0f);
    float reflectivity = 0.0f;
    bool useTexture = true;

    GLuint vertexArrayID, vertexBufferID, indexBufferID, colorBufferID, uvBufferID, normalBufferID, textureID;
    GLuint mvpMatrixID, modelMatrixID, textureSamplerID, useTextureID, baseColorID, emissiveColorID, materialReflectivityID, programID;

    GLfloat vertex_buffer_data[54] = {
        0.0f, 1.0f, 0.0f,  -1.0f, -1.0f, 1.0f,  1.0f, -1.0f, 1.0f,
        0.0f, 1.0f, 0.0f,  1.0f, -1.0f, 1.0f,   1.0f, -1.0f, -1.0f,
        0.0f, 1.0f, 0.0f,  1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f,
        0.0f, 1.0f, 0.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, 1.0f,
        -1.0f, -1.0f, 1.0f,  1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f,
        -1.0f, -1.0f, 1.0f,  1.0f, -1.0f, 1.0f,   1.0f, -1.0f, -1.0f
    };

    GLfloat color_buffer_data[54];

    GLfloat normal_buffer_data[54] = {
         0.0f,  0.4472136f,  0.8944272f,   0.0f,  0.4472136f,  0.8944272f,   0.0f,  0.4472136f,  0.8944272f,
         0.8944272f,  0.4472136f,  0.0f,   0.8944272f,  0.4472136f,  0.0f,   0.8944272f,  0.4472136f,  0.0f,
         0.0f,  0.4472136f, -0.8944272f,   0.0f,  0.4472136f, -0.8944272f,   0.0f,  0.4472136f, -0.8944272f,
        -0.8944272f,  0.4472136f,  0.0f,  -0.8944272f,  0.4472136f,  0.0f,  -0.8944272f,  0.4472136f,  0.0f,
         0.0f, -1.0f,  0.0f,               0.0f, -1.0f,  0.0f,               0.0f, -1.0f,  0.0f,
         0.0f, -1.0f,  0.0f,               0.0f, -1.0f,  0.0f,               0.0f, -1.0f,  0.0f
    };

    GLfloat uv_buffer_data[36] = {
        0.5f, 1.0f,  0.0f, 0.0f,  1.0f, 0.0f,
        0.5f, 1.0f,  0.0f, 0.0f,  1.0f, 0.0f,
        0.5f, 1.0f,  0.0f, 0.0f,  1.0f, 0.0f,
        0.5f, 1.0f,  0.0f, 0.0f,  1.0f, 0.0f,
        0.0f, 1.0f,  1.0f, 0.0f,  0.0f, 0.0f,
        0.0f, 1.0f,  1.0f, 1.0f,  1.0f, 0.0f
    };

    GLuint index_buffer_data[18] = {
        0,1,2, 3,4,5, 6,7,8, 9,10,11, 12,13,14, 15,16,17
    };

    void initialize(glm::vec3 pos, glm::vec3 sc, GLuint tex, GLuint prog);
    void render(glm::mat4 cameraMatrix);
    void cleanup();
};

// Skybox cube rendered from inside, mapping a single landscape image
struct Skybox {
    glm::vec3 position;
    glm::vec3 scale;

    GLfloat vertex_buffer_data[72] = {
       -1.0f, -1.0f, 1.0f,  1.0f, -1.0f, 1.0f,  1.0f, 1.0f, 1.0f,  -1.0f, 1.0f, 1.0f,
       1.0f, -1.0f, -1.0f,  -1.0f, -1.0f, -1.0f,  -1.0f, 1.0f, -1.0f,  1.0f, 1.0f, -1.0f,
       -1.0f, -1.0f, -1.0f,  -1.0f, -1.0f, 1.0f,  -1.0f, 1.0f, 1.0f,  -1.0f, 1.0f, -1.0f,
       1.0f, -1.0f, 1.0f,  1.0f, -1.0f, -1.0f,  1.0f, 1.0f, -1.0f,  1.0f, 1.0f, 1.0f,
       -1.0f, 1.0f, 1.0f,  1.0f, 1.0f, 1.0f,  1.0f, 1.0f, -1.0f,  -1.0f, 1.0f, -1.0f,
       -1.0f, -1.0f, -1.0f,  1.0f, -1.0f, -1.0f,  1.0f, -1.0f, 1.0f,  -1.0f, -1.0f, 1.0f,
    };

    GLfloat color_buffer_data[72];

    GLfloat normal_buffer_data[72] = {
        0.0f, 0.0f, -1.0f,  0.0f, 0.0f, -1.0f,  0.0f, 0.0f, -1.0f,  0.0f, 0.0f, -1.0f,
        0.0f, 0.0f,  1.0f,  0.0f, 0.0f,  1.0f,  0.0f, 0.0f,  1.0f,  0.0f, 0.0f,  1.0f,
        1.0f, 0.0f,  0.0f,  1.0f, 0.0f,  0.0f,  1.0f, 0.0f,  0.0f,  1.0f, 0.0f,  0.0f,
       -1.0f, 0.0f,  0.0f, -1.0f, 0.0f,  0.0f, -1.0f, 0.0f,  0.0f, -1.0f, 0.0f,  0.0f,
        0.0f, -1.0f, 0.0f,  0.0f, -1.0f, 0.0f,  0.0f, -1.0f, 0.0f,  0.0f, -1.0f, 0.0f,
        0.0f,  1.0f, 0.0f,  0.0f,  1.0f, 0.0f,  0.0f,  1.0f, 0.0f,  0.0f,  1.0f, 0.0f,
    };

    GLfloat uv_buffer_data[48] = {
      0.252f, 0.335f,  0.498f, 0.335f,  0.498f, 0.664f,  0.252f, 0.664f,
      0.752f, 0.335f,  0.998f, 0.335f,  0.998f, 0.664f,  0.752f, 0.664f,
      0.002f, 0.335f,  0.248f, 0.335f,  0.248f, 0.664f,  0.002f, 0.664f,
      0.502f, 0.335f,  0.748f, 0.335f,  0.748f, 0.664f,  0.502f, 0.664f,
      0.252f, 0.666f,  0.498f, 0.666f,  0.498f, 0.998f,  0.252f, 0.998f,
      0.252f, 0.002f,  0.498f, 0.002f,  0.498f, 0.333f,  0.252f, 0.333f,
    };

    GLuint index_buffer_data[36] = {
       0, 2, 1,   0, 3, 2,
       4, 6, 5,   4, 7, 6,
       8, 10, 9,  8, 11, 10,
       12, 14, 13, 12, 15, 14,
       16, 18, 17, 16, 19, 18,
       20, 22, 21, 20, 23, 22,
    };

    GLuint vertexArrayID, vertexBufferID, indexBufferID, colorBufferID, uvBufferID, normalBufferID, textureID;
    GLuint mvpMatrixID, modelMatrixID, textureSamplerID, useTextureID, baseColorID, emissiveColorID, materialReflectivityID, programID;

    void initialize(glm::vec3 position, glm::vec3 scale, GLuint loadedProgramID);
    void render(glm::mat4 cameraMatrix);
    void cleanup();
};

// Lightweight instance transform referencing the shared Building, Tube, and Pyramid meshes
struct WorldObject {
    int type; // 0 = Building (snow/ice/rock), 1 = Tube (trunk), 2 = Pyramid (canopy)
    glm::vec3 position;
    glm::vec3 scale;
    float rotationY;
    GLuint facadeTextureID;
    GLuint roofTextureID;
    glm::vec3 baseColor;
    float reflectivity;
};

struct ChunkManager {
    GLuint sharedProgramID;

    GLuint snowTextureID;
    GLuint iceTextureID;
    GLuint barkTextureID;
    GLuint leavesTextureID;
    GLuint stoneTextureID;

    // Canonical Lab 2 primitives allocated once and instanced across infinite chunks
    Building sharedBox;
    Tube sharedTrunk;
    Pyramid sharedCanopy;
    Skybox skybox;

    float tileSpacing = 30.0f; // Matches Lab 2's 30.0f grid spacing
    int chunkRadius = 3;       // Renders a 7x7 grid around the walking character
    std::map<std::pair<int, int>, std::vector<WorldObject>> activeChunks;

    void initialize();
    float getLakeCenterX(float worldZ) const;
    float hashChance(int x, int z, int seed) const;
    std::vector<WorldObject> generateChunk(int cx, int cz);
    void update(glm::vec3 playerPos);
    glm::vec3 resolveCollisions(glm::vec3 playerPos, float playerRadius);
    void render(glm::mat4 vp, glm::vec3 eye_center);
    void cleanup();
};
