#include "world/chunk_manager.h"

#include <stb/stb_image.h>
#include <iostream>
#include <cmath>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

static void setObjectUniforms(
    GLuint programID,
    const glm::mat4& vpMatrix,
    const glm::vec3& position,
    const glm::vec3& scale,
    float rotationYDeg,
    GLuint textureID,
    bool useTexture,
    const glm::vec3& baseColor,
    const glm::vec3& emissiveColor,
    float reflectivity)
{
    glm::mat4 modelMatrix = glm::mat4(1.0f);
    modelMatrix = glm::translate(modelMatrix, position);
    if (rotationYDeg != 0.0f) {
        modelMatrix = glm::rotate(modelMatrix, glm::radians(rotationYDeg), glm::vec3(0.0f, 1.0f, 0.0f));
    }
    modelMatrix = glm::scale(modelMatrix, scale);

    glm::mat4 mvp = vpMatrix * modelMatrix;

    glUniformMatrix4fv(glGetUniformLocation(programID, "MVP"), 1, GL_FALSE, &mvp[0][0]);
    glUniformMatrix4fv(glGetUniformLocation(programID, "Model"), 1, GL_FALSE, &modelMatrix[0][0]);

    glUniform1i(glGetUniformLocation(programID, "useTexture"), useTexture ? 1 : 0);
    glUniform3fv(glGetUniformLocation(programID, "baseColor"), 1, &baseColor[0]);
    glUniform3fv(glGetUniformLocation(programID, "emissiveColor"), 1, &emissiveColor[0]);
    glUniform1f(glGetUniformLocation(programID, "materialReflectivity"), reflectivity);

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, textureID);
    glUniform1i(glGetUniformLocation(programID, "textureSampler"), 0);
}



// BoxMesh (Adapted from Lab 2's Building struct with outward normals)

void BoxMesh::initialize() {
    GLfloat vertex_buffer_data[72] = {
        -1.0f, -1.0f,  1.0f,   1.0f, -1.0f,  1.0f,   1.0f,  1.0f,  1.0f,  -1.0f,  1.0f,  1.0f, // Front (+Z)
         1.0f, -1.0f, -1.0f,  -1.0f, -1.0f, -1.0f,  -1.0f,  1.0f, -1.0f,   1.0f,  1.0f, -1.0f, // Back (-Z)
        -1.0f, -1.0f, -1.0f,  -1.0f, -1.0f,  1.0f,  -1.0f,  1.0f,  1.0f,  -1.0f,  1.0f, -1.0f, // Left (-X)
         1.0f, -1.0f,  1.0f,   1.0f, -1.0f, -1.0f,   1.0f,  1.0f, -1.0f,   1.0f,  1.0f,  1.0f, // Right (+X)
        -1.0f,  1.0f,  1.0f,   1.0f,  1.0f,  1.0f,   1.0f,  1.0f, -1.0f,  -1.0f,  1.0f, -1.0f, // Top (+Y)
        -1.0f, -1.0f, -1.0f,   1.0f, -1.0f, -1.0f,   1.0f, -1.0f,  1.0f,  -1.0f, -1.0f,  1.0f  // Bottom (-Y)
    };

    GLfloat uv_buffer_data[48] = {
        0.0f, 1.0f,  1.0f, 1.0f,  1.0f, 0.0f,  0.0f, 0.0f,
        0.0f, 1.0f,  1.0f, 1.0f,  1.0f, 0.0f,  0.0f, 0.0f,
        0.0f, 1.0f,  1.0f, 1.0f,  1.0f, 0.0f,  0.0f, 0.0f,
        0.0f, 1.0f,  1.0f, 1.0f,  1.0f, 0.0f,  0.0f, 0.0f,
        0.0f, 1.0f,  1.0f, 1.0f,  1.0f, 0.0f,  0.0f, 0.0f,
        0.0f, 1.0f,  1.0f, 1.0f,  1.0f, 0.0f,  0.0f, 0.0f
    };

    GLfloat normal_buffer_data[72] = {
         0.0f,  0.0f,  1.0f,   0.0f,  0.0f,  1.0f,   0.0f,  0.0f,  1.0f,   0.0f,  0.0f,  1.0f,
         0.0f,  0.0f, -1.0f,   0.0f,  0.0f, -1.0f,   0.0f,  0.0f, -1.0f,   0.0f,  0.0f, -1.0f,
        -1.0f,  0.0f,  0.0f,  -1.0f,  0.0f,  0.0f,  -1.0f,  0.0f,  0.0f,  -1.0f,  0.0f,  0.0f,
         1.0f,  0.0f,  0.0f,   1.0f,  0.0f,  0.0f,   1.0f,  0.0f,  0.0f,   1.0f,  0.0f,  0.0f,
         0.0f,  1.0f,  0.0f,   0.0f,  1.0f,  0.0f,   0.0f,  1.0f,  0.0f,   0.0f,  1.0f,  0.0f,
         0.0f, -1.0f,  0.0f,   0.0f, -1.0f,  0.0f,   0.0f, -1.0f,  0.0f,   0.0f, -1.0f,  0.0f
    };

    GLuint index_buffer_data[36] = {
         0,  1,  2,   0,  2,  3,
         4,  5,  6,   4,  6,  7,
         8,  9, 10,   8, 10, 11,
        12, 13, 14,  12, 14, 15,
        16, 17, 18,  16, 18, 19,
        20, 21, 22,  20, 22, 23
    };

    glGenVertexArrays(1, &vertexArrayID);
    glBindVertexArray(vertexArrayID);

    glGenBuffers(1, &vertexBufferID);
    glBindBuffer(GL_ARRAY_BUFFER, vertexBufferID);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertex_buffer_data), vertex_buffer_data, GL_STATIC_DRAW);

    glGenBuffers(1, &uvBufferID);
    glBindBuffer(GL_ARRAY_BUFFER, uvBufferID);
    glBufferData(GL_ARRAY_BUFFER, sizeof(uv_buffer_data), uv_buffer_data, GL_STATIC_DRAW);

    glGenBuffers(1, &normalBufferID);
    glBindBuffer(GL_ARRAY_BUFFER, normalBufferID);
    glBufferData(GL_ARRAY_BUFFER, sizeof(normal_buffer_data), normal_buffer_data, GL_STATIC_DRAW);

    glGenBuffers(1, &indexBufferID);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, indexBufferID);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(index_buffer_data), index_buffer_data, GL_STATIC_DRAW);

    glBindVertexArray(0);
}

void BoxMesh::render(
    GLuint programID,
    const glm::mat4& vpMatrix,
    const glm::vec3& position,
    const glm::vec3& scale,
    float rotationYDeg,
    GLuint textureID,
    bool useTexture,
    const glm::vec3& baseColor,
    float reflectivity) const
{
    glBindVertexArray(vertexArrayID);

    glEnableVertexAttribArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, vertexBufferID);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 0, (void*)0);

    glEnableVertexAttribArray(1);
    glBindBuffer(GL_ARRAY_BUFFER, uvBufferID);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 0, (void*)0);

    glEnableVertexAttribArray(2);
    glBindBuffer(GL_ARRAY_BUFFER, normalBufferID);
    glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, 0, (void*)0);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, indexBufferID);

    setObjectUniforms(
        programID, vpMatrix, position, scale, rotationYDeg,
        textureID, useTexture, baseColor, glm::vec3(0.0f), reflectivity
    );

    glDrawElements(GL_TRIANGLES, 36, GL_UNSIGNED_INT, (void*)0);

    glDisableVertexAttribArray(0);
    glDisableVertexAttribArray(1);
    glDisableVertexAttribArray(2);
    glBindVertexArray(0);
}

void BoxMesh::cleanup() {
    glDeleteBuffers(1, &vertexBufferID);
    glDeleteBuffers(1, &uvBufferID);
    glDeleteBuffers(1, &normalBufferID);
    glDeleteBuffers(1, &indexBufferID);
    glDeleteVertexArrays(1, &vertexArrayID);
}


// CylinderMesh (Adapted from Lab 2's Tube struct with radial normals)

void CylinderMesh::initialize(int segments) {
    std::vector<GLfloat> v_data, uv_data, n_data;
    std::vector<GLuint> i_data;

    for (int i = 0; i < segments; ++i) {
        float a1 = (float)i / segments * 2.0f * (float)M_PI;
        float a2 = (float)(i + 1) / segments * 2.0f * (float)M_PI;

        float x1 = std::cos(a1), z1 = std::sin(a1);
        float x2 = std::cos(a2), z2 = std::sin(a2);

        GLuint start = (GLuint)(v_data.size() / 3);

        v_data.insert(v_data.end(), {
            x1, -1.0f, z1,   x2, -1.0f, z2,   x2, 1.0f, z2,   x1, 1.0f, z1
        });

        uv_data.insert(uv_data.end(), {
            0.0f, 0.0f,   1.0f, 0.0f,   1.0f, 1.0f,   0.0f, 1.0f
        });

        n_data.insert(n_data.end(), {
            x1, 0.0f, z1,   x2, 0.0f, z2,   x2, 0.0f, z2,   x1, 0.0f, z1
        });

        i_data.insert(i_data.end(), {
            start, start + 1, start + 2,
            start, start + 2, start + 3
        });
    }

    GLuint topVStart = (GLuint)(v_data.size() / 3);
    v_data.insert(v_data.end(), {0.0f, 1.0f, 0.0f});
    uv_data.insert(uv_data.end(), {0.5f, 0.5f});
    n_data.insert(n_data.end(), {0.0f, 1.0f, 0.0f});

    for (int i = 0; i <= segments; ++i) {
        float a = (float)i / segments * 2.0f * (float)M_PI;
        float x = std::cos(a), z = std::sin(a);
        v_data.insert(v_data.end(), {x, 1.0f, z});
        uv_data.insert(uv_data.end(), {x * 0.5f + 0.5f, z * 0.5f + 0.5f});
        n_data.insert(n_data.end(), {0.0f, 1.0f, 0.0f});
    }

    for (int i = 0; i < segments; ++i) {
        i_data.insert(i_data.end(), {
            topVStart,
            topVStart + 1 + (GLuint)i + 1,
            topVStart + 1 + (GLuint)i
        });
    }

    GLuint btmVStart = (GLuint)(v_data.size() / 3);
    v_data.insert(v_data.end(), {0.0f, -1.0f, 0.0f});
    uv_data.insert(uv_data.end(), {0.5f, 0.5f});
    n_data.insert(n_data.end(), {0.0f, -1.0f, 0.0f});

    for (int i = 0; i <= segments; ++i) {
        float a = (float)i / segments * 2.0f * (float)M_PI;
        float x = std::cos(a), z = std::sin(a);
        v_data.insert(v_data.end(), {x, -1.0f, z});
        uv_data.insert(uv_data.end(), {x * 0.5f + 0.5f, z * 0.5f + 0.5f});
        n_data.insert(n_data.end(), {0.0f, -1.0f, 0.0f});
    }

    for (int i = 0; i < segments; ++i) {
        i_data.insert(i_data.end(), {
            btmVStart,
            btmVStart + 1 + (GLuint)i,
            btmVStart + 1 + (GLuint)i + 1
        });
    }

    numIndices = (int)i_data.size();

    glGenVertexArrays(1, &vertexArrayID);
    glBindVertexArray(vertexArrayID);

    glGenBuffers(1, &vertexBufferID);
    glBindBuffer(GL_ARRAY_BUFFER, vertexBufferID);
    glBufferData(GL_ARRAY_BUFFER, v_data.size() * sizeof(GLfloat), v_data.data(), GL_STATIC_DRAW);

    glGenBuffers(1, &uvBufferID);
    glBindBuffer(GL_ARRAY_BUFFER, uvBufferID);
    glBufferData(GL_ARRAY_BUFFER, uv_data.size() * sizeof(GLfloat), uv_data.data(), GL_STATIC_DRAW);

    glGenBuffers(1, &normalBufferID);
    glBindBuffer(GL_ARRAY_BUFFER, normalBufferID);
    glBufferData(GL_ARRAY_BUFFER, n_data.size() * sizeof(GLfloat), n_data.data(), GL_STATIC_DRAW);

    glGenBuffers(1, &indexBufferID);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, indexBufferID);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, i_data.size() * sizeof(GLuint), i_data.data(), GL_STATIC_DRAW);

    glBindVertexArray(0);
}

void CylinderMesh::render(
    GLuint programID,
    const glm::mat4& vpMatrix,
    const glm::vec3& position,
    const glm::vec3& scale,
    float rotationYDeg,
    GLuint textureID,
    bool useTexture,
    const glm::vec3& baseColor,
    float reflectivity) const
{
    glBindVertexArray(vertexArrayID);

    glEnableVertexAttribArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, vertexBufferID);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 0, (void*)0);

    glEnableVertexAttribArray(1);
    glBindBuffer(GL_ARRAY_BUFFER, uvBufferID);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 0, (void*)0);

    glEnableVertexAttribArray(2);
    glBindBuffer(GL_ARRAY_BUFFER, normalBufferID);
    glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, 0, (void*)0);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, indexBufferID);

    setObjectUniforms(
        programID, vpMatrix, position, scale, rotationYDeg,
        textureID, useTexture, baseColor, glm::vec3(0.0f), reflectivity
    );

    glDrawElements(GL_TRIANGLES, numIndices, GL_UNSIGNED_INT, (void*)0);

    glDisableVertexAttribArray(0);
    glDisableVertexAttribArray(1);
    glDisableVertexAttribArray(2);
    glBindVertexArray(0);
}

void CylinderMesh::cleanup() {
    glDeleteBuffers(1, &vertexBufferID);
    glDeleteBuffers(1, &uvBufferID);
    glDeleteBuffers(1, &normalBufferID);
    glDeleteBuffers(1, &indexBufferID);
    glDeleteVertexArrays(1, &vertexArrayID);
}


// PyramidMesh (Adapted from Lab 2's Pyramid struct with sloped face normals)

void PyramidMesh::initialize() {
    GLfloat vertex_buffer_data[54] = {
        0.0f,  1.0f,  0.0f,  -1.0f, -1.0f,  1.0f,   1.0f, -1.0f,  1.0f, // Front
        0.0f,  1.0f,  0.0f,   1.0f, -1.0f,  1.0f,   1.0f, -1.0f, -1.0f, // Right
        0.0f,  1.0f,  0.0f,   1.0f, -1.0f, -1.0f,  -1.0f, -1.0f, -1.0f, // Back
        0.0f,  1.0f,  0.0f,  -1.0f, -1.0f, -1.0f,  -1.0f, -1.0f,  1.0f, // Left
       -1.0f, -1.0f,  1.0f,   1.0f, -1.0f, -1.0f,  -1.0f, -1.0f, -1.0f, // Base 1
       -1.0f, -1.0f,  1.0f,   1.0f, -1.0f,  1.0f,   1.0f, -1.0f, -1.0f  // Base 2
    };

    GLfloat uv_buffer_data[36] = {
        0.5f, 1.0f,  0.0f, 0.0f,  1.0f, 0.0f,
        0.5f, 1.0f,  0.0f, 0.0f,  1.0f, 0.0f,
        0.5f, 1.0f,  0.0f, 0.0f,  1.0f, 0.0f,
        0.5f, 1.0f,  0.0f, 0.0f,  1.0f, 0.0f,
        0.0f, 1.0f,  1.0f, 0.0f,  0.0f, 0.0f,
        0.0f, 1.0f,  1.0f, 1.0f,  1.0f, 0.0f
    };

    const float ny = 0.4472136f; 
    const float nz = 0.8944272f; 
    GLfloat normal_buffer_data[54] = {
         0.0f,  ny,   nz,    0.0f,  ny,   nz,    0.0f,  ny,   nz,
          nz,   ny,  0.0f,    nz,   ny,  0.0f,    nz,   ny,  0.0f,
         0.0f,  ny,  -nz,    0.0f,  ny,  -nz,    0.0f,  ny,  -nz,
         -nz,   ny,  0.0f,   -nz,   ny,  0.0f,   -nz,   ny,  0.0f,
         0.0f, -1.0f, 0.0f,  0.0f, -1.0f, 0.0f,  0.0f, -1.0f, 0.0f,
         0.0f, -1.0f, 0.0f,  0.0f, -1.0f, 0.0f,  0.0f, -1.0f, 0.0f
    };

    GLuint index_buffer_data[18] = {
        0, 1, 2,  3, 4, 5,  6, 7, 8,  9, 10, 11,  12, 13, 14,  15, 16, 17
    };

    glGenVertexArrays(1, &vertexArrayID);
    glBindVertexArray(vertexArrayID);

    glGenBuffers(1, &vertexBufferID);
    glBindBuffer(GL_ARRAY_BUFFER, vertexBufferID);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertex_buffer_data), vertex_buffer_data, GL_STATIC_DRAW);

    glGenBuffers(1, &uvBufferID);
    glBindBuffer(GL_ARRAY_BUFFER, uvBufferID);
    glBufferData(GL_ARRAY_BUFFER, sizeof(uv_buffer_data), uv_buffer_data, GL_STATIC_DRAW);

    glGenBuffers(1, &normalBufferID);
    glBindBuffer(GL_ARRAY_BUFFER, normalBufferID);
    glBufferData(GL_ARRAY_BUFFER, sizeof(normal_buffer_data), normal_buffer_data, GL_STATIC_DRAW);

    glGenBuffers(1, &indexBufferID);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, indexBufferID);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(index_buffer_data), index_buffer_data, GL_STATIC_DRAW);

    glBindVertexArray(0);
}

void PyramidMesh::render(
    GLuint programID,
    const glm::mat4& vpMatrix,
    const glm::vec3& position,
    const glm::vec3& scale,
    float rotationYDeg,
    GLuint textureID,
    bool useTexture,
    const glm::vec3& baseColor,
    float reflectivity) const
{
    glBindVertexArray(vertexArrayID);

    glEnableVertexAttribArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, vertexBufferID);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 0, (void*)0);

    glEnableVertexAttribArray(1);
    glBindBuffer(GL_ARRAY_BUFFER, uvBufferID);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 0, (void*)0);

    glEnableVertexAttribArray(2);
    glBindBuffer(GL_ARRAY_BUFFER, normalBufferID);
    glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, 0, (void*)0);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, indexBufferID);

    setObjectUniforms(
        programID, vpMatrix, position, scale, rotationYDeg,
        textureID, useTexture, baseColor, glm::vec3(0.0f), reflectivity
    );

    glDrawElements(GL_TRIANGLES, 18, GL_UNSIGNED_INT, (void*)0);

    glDisableVertexAttribArray(0);
    glDisableVertexAttribArray(1);
    glDisableVertexAttribArray(2);
    glBindVertexArray(0);
}

void PyramidMesh::cleanup() {
    glDeleteBuffers(1, &vertexBufferID);
    glDeleteBuffers(1, &uvBufferID);
    glDeleteBuffers(1, &normalBufferID);
    glDeleteBuffers(1, &indexBufferID);
    glDeleteVertexArrays(1, &vertexArrayID);
}

// SkyboxMesh (Adapted directly from Lab 2's Skybox struct)

void SkyboxMesh::initialize(const char* skyTexturePath) {
    GLfloat vertex_buffer_data[72] = {
       -1.0f, -1.0f,  1.0f,   1.0f, -1.0f,  1.0f,   1.0f,  1.0f,  1.0f,  -1.0f,  1.0f,  1.0f,
        1.0f, -1.0f, -1.0f,  -1.0f, -1.0f, -1.0f,  -1.0f,  1.0f, -1.0f,   1.0f,  1.0f, -1.0f,
       -1.0f, -1.0f, -1.0f,  -1.0f, -1.0f,  1.0f,  -1.0f,  1.0f,  1.0f,  -1.0f,  1.0f, -1.0f,
        1.0f, -1.0f,  1.0f,   1.0f, -1.0f, -1.0f,   1.0f,  1.0f, -1.0f,   1.0f,  1.0f,  1.0f,
       -1.0f,  1.0f,  1.0f,   1.0f,  1.0f,  1.0f,   1.0f,  1.0f, -1.0f,  -1.0f,  1.0f, -1.0f,
       -1.0f, -1.0f, -1.0f,   1.0f, -1.0f, -1.0f,   1.0f, -1.0f,  1.0f,  -1.0f, -1.0f,  1.0f
    };

    // 0.002f inset from Lab 2 to prevent cross-atlas texture bleeding
    GLfloat uv_buffer_data[48] = {
        0.252f, 0.335f,  0.498f, 0.335f,  0.498f, 0.664f,  0.252f, 0.664f,
        0.752f, 0.335f,  0.998f, 0.335f,  0.998f, 0.664f,  0.752f, 0.664f,
        0.002f, 0.335f,  0.248f, 0.335f,  0.248f, 0.664f,  0.002f, 0.664f,
        0.502f, 0.335f,  0.748f, 0.335f,  0.748f, 0.664f,  0.502f, 0.664f,
        0.252f, 0.666f,  0.498f, 0.666f,  0.498f, 0.998f,  0.252f, 0.998f,
        0.252f, 0.002f,  0.498f, 0.002f,  0.498f, 0.333f,  0.252f, 0.333f
    };

    GLfloat normal_buffer_data[72] = {
        0.0f, 0.0f, -1.0f,  0.0f, 0.0f, -1.0f,  0.0f, 0.0f, -1.0f,  0.0f, 0.0f, -1.0f,
        0.0f, 0.0f,  1.0f,  0.0f, 0.0f,  1.0f,  0.0f, 0.0f,  1.0f,  0.0f, 0.0f,  1.0f,
        1.0f, 0.0f,  0.0f,  1.0f, 0.0f,  0.0f,  1.0f, 0.0f,  0.0f,  1.0f, 0.0f,  0.0f,
       -1.0f, 0.0f,  0.0f, -1.0f, 0.0f,  0.0f, -1.0f, 0.0f,  0.0f, -1.0f, 0.0f,  0.0f,
        0.0f, -1.0f, 0.0f,  0.0f, -1.0f, 0.0f,  0.0f, -1.0f, 0.0f,  0.0f, -1.0f, 0.0f,
        0.0f,  1.0f, 0.0f,  0.0f,  1.0f, 0.0f,  0.0f,  1.0f, 0.0f,  0.0f,  1.0f, 0.0f
    };

    GLuint index_buffer_data[36] = {
        0,  2,  1,   0,  3,  2,
        4,  6,  5,   4,  7,  6,
        8, 10,  9,   8, 11, 10,
       12, 14, 13,  12, 15, 14,
       16, 18, 17,  16, 19, 18,
       20, 22, 21,  20, 23, 22
    };

    glGenVertexArrays(1, &vertexArrayID);
    glBindVertexArray(vertexArrayID);

    glGenBuffers(1, &vertexBufferID);
    glBindBuffer(GL_ARRAY_BUFFER, vertexBufferID);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertex_buffer_data), vertex_buffer_data, GL_STATIC_DRAW);

    glGenBuffers(1, &uvBufferID);
    glBindBuffer(GL_ARRAY_BUFFER, uvBufferID);
    glBufferData(GL_ARRAY_BUFFER, sizeof(uv_buffer_data), uv_buffer_data, GL_STATIC_DRAW);

    glGenBuffers(1, &normalBufferID);
    glBindBuffer(GL_ARRAY_BUFFER, normalBufferID);
    glBufferData(GL_ARRAY_BUFFER, sizeof(normal_buffer_data), normal_buffer_data, GL_STATIC_DRAW);

    glGenBuffers(1, &indexBufferID);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, indexBufferID);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(index_buffer_data), index_buffer_data, GL_STATIC_DRAW);

    glBindVertexArray(0);

    int w = 0, h = 0, channels = 0;
    uint8_t* img = stbi_load(skyTexturePath, &w, &h, &channels, 3);

    glGenTextures(1, &textureID);
    glBindTexture(GL_TEXTURE_2D, textureID);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    if (img) {
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, w, h, 0, GL_RGB, GL_UNSIGNED_BYTE, img);
        stbi_image_free(img);
    } else {
        unsigned char nightPixel[3] = {10, 16, 32};
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, 1, 1, 0, GL_RGB, GL_UNSIGNED_BYTE, nightPixel);
    }
}

void SkyboxMesh::render(GLuint programID, const glm::mat4& vpMatrix, const glm::vec3& cameraPos, float scaleSize) const {
    glDepthMask(GL_FALSE);
    glBindVertexArray(vertexArrayID);

    glEnableVertexAttribArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, vertexBufferID);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 0, (void*)0);

    glEnableVertexAttribArray(1);
    glBindBuffer(GL_ARRAY_BUFFER, uvBufferID);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 0, (void*)0);

    glEnableVertexAttribArray(2);
    glBindBuffer(GL_ARRAY_BUFFER, normalBufferID);
    glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, 0, (void*)0);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, indexBufferID);

    setObjectUniforms(
        programID, vpMatrix, cameraPos, glm::vec3(scaleSize), 0.0f,
        textureID, true, glm::vec3(0.15f, 0.20f, 0.35f), glm::vec3(0.02f, 0.03f, 0.07f), 0.0f
    );

    glDrawElements(GL_TRIANGLES, 36, GL_UNSIGNED_INT, (void*)0);

    glDisableVertexAttribArray(0);
    glDisableVertexAttribArray(1);
    glDisableVertexAttribArray(2);
    glBindVertexArray(0);
    glDepthMask(GL_TRUE);
}

void SkyboxMesh::cleanup() {
    glDeleteBuffers(1, &vertexBufferID);
    glDeleteBuffers(1, &uvBufferID);
    glDeleteBuffers(1, &normalBufferID);
    glDeleteBuffers(1, &indexBufferID);
    glDeleteVertexArrays(1, &vertexArrayID);
    glDeleteTextures(1, &textureID);
}


// ChunkManager (Infinite Procedural Snowy Forest + Frozen Lake)

GLuint ChunkManager::loadTextureTile(const char* filepath, unsigned char r, unsigned char g, unsigned char b) {
    int w = 0, h = 0, channels = 0;
    uint8_t* img = stbi_load(filepath, &w, &h, &channels, 3);

    GLuint texture = 0;
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    if (img) {
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, w, h, 0, GL_RGB, GL_UNSIGNED_BYTE, img);
        glGenerateMipmap(GL_TEXTURE_2D);
        stbi_image_free(img);
    } else {
        // Fallback 1x1 albedo texture so scene renders cleanly even before custom textures are added
        unsigned char fallback[3] = {r, g, b};
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, 1, 1, 0, GL_RGB, GL_UNSIGNED_BYTE, fallback);
        glGenerateMipmap(GL_TEXTURE_2D);
    }

    return texture;
}

unsigned int ChunkManager::hash2D(int x, int z, unsigned int seed) {
    unsigned int h = (unsigned int)(x * 374761393) + (unsigned int)(z * 668265263) + seed * 1442695041u;
    h = (h ^ (h >> 13)) * 1274126177u;
    return h ^ (h >> 16);
}

float ChunkManager::hashFloat(int x, int z, unsigned int seed) {
    return (float)(hash2D(x, z, seed) & 0x00FFFFFFu) / (float)0x01000000u;
}

float ChunkManager::getLakeCenterX(float worldZ) const {
    // Gentle winding frozen river/lake centerline along the Z axis
    return std::sin(worldZ * 0.035f) * 20.0f - 8.0f;
}

void ChunkManager::initialize() {
    boxMesh.initialize();
    cylinderMesh.initialize(10);
    pyramidMesh.initialize();

    snowTextureID = loadTextureTile("assets/textures/snow.jpg", 235, 240, 248);
    iceTextureID  = loadTextureTile("assets/textures/ice.jpg",  165, 200, 225);
    barkTextureID = loadTextureTile("assets/textures/bark.jpg",  75,  52,  36);
    pineTextureID = loadTextureTile("assets/textures/pine.jpg",  38,  72,  52);
    rockTextureID = loadTextureTile("assets/textures/stone.jpg", 110, 118, 128);

    skyboxMesh.initialize("assets/textures/sky.png");

    // Pre-populate initial chunks around the origin
    update(glm::vec3(0.0f));
}

WorldChunk ChunkManager::generateChunk(int cx, int cz) const {
    WorldChunk chunk;
    chunk.chunkX = cx;
    chunk.chunkZ = cz;

    float halfChunk = chunkSize * 0.5f;
    float centerX = cx * chunkSize;
    float centerZ = cz * chunkSize;

    const int subDiv = 3;
    float subSize = chunkSize / (float)subDiv;
    float subHalf = subSize * 0.5f;

    for (int sx = 0; sx < subDiv; ++sx) {
        for (int sz = 0; sz < subDiv; ++sz) {
            float tileX = (centerX - halfChunk) + (sx + 0.5f) * subSize;
            float tileZ = (centerZ - halfChunk) + (sz + 0.5f) * subSize;

            int cellX = cx * subDiv + sx;
            int cellZ = cz * subDiv + sz;

            float lakeCenter = getLakeCenterX(tileZ);
            float distToLake = std::abs(tileX - lakeCenter);

            if (distToLake < 11.0f) {
                WorldObject iceTile;
                iceTile.shape = SHAPE_BOX;
                iceTile.position = glm::vec3(tileX, -1.06f, tileZ);
                iceTile.scale = glm::vec3(subHalf, 1.0f, subHalf);
                iceTile.rotationY = 0.0f;
                iceTile.textureID = iceTextureID;
                iceTile.useTexture = true;
                iceTile.baseColor = glm::vec3(0.78f, 0.88f, 0.96f);
                iceTile.reflectivity = 0.85f;
                chunk.objects.push_back(iceTile);
            } else {
                WorldObject snowTile;
                snowTile.shape = SHAPE_BOX;
                snowTile.position = glm::vec3(tileX, -1.0f, tileZ);
                snowTile.scale = glm::vec3(subHalf, 1.0f, subHalf);
                snowTile.rotationY = 0.0f;
                snowTile.textureID = snowTextureID;
                snowTile.useTexture = true;
                snowTile.baseColor = glm::vec3(0.95f, 0.97f, 1.0f);
                snowTile.reflectivity = 0.0f;
                chunk.objects.push_back(snowTile);

                if (distToLake > 16.0f) {
                    float spawnRoll = hashFloat(cellX, cellZ, 101u);
                    float jitterX = (hashFloat(cellX, cellZ, 202u) - 0.5f) * (subSize * 0.55f);
                    float jitterZ = (hashFloat(cellX, cellZ, 303u) - 0.5f) * (subSize * 0.55f);
                    float propX = tileX + jitterX;
                    float propZ = tileZ + jitterZ;

                    if (spawnRoll < 0.58f) {
                        float heightScale = 0.85f + hashFloat(cellX, cellZ, 404u) * 0.75f;
                        float trunkH = 1.6f * heightScale;
                        float trunkR = 0.35f * heightScale;

                        WorldObject trunk;
                        trunk.shape = SHAPE_CYLINDER;
                        trunk.position = glm::vec3(propX, trunkH, propZ);
                        trunk.scale = glm::vec3(trunkR, trunkH, trunkR);
                        trunk.rotationY = 0.0f;
                        trunk.textureID = barkTextureID;
                        trunk.useTexture = true;
                        trunk.baseColor = glm::vec3(0.45f, 0.32f, 0.22f);
                        trunk.reflectivity = 0.0f;
                        chunk.objects.push_back(trunk);

                        for (int tier = 0; tier < 3; ++tier) {
                            float tierFactor = 1.0f - 0.24f * tier;
                            float tierRadius = 2.4f * heightScale * tierFactor;
                            float tierHalfH = 2.1f * heightScale * tierFactor;
                            float tierCenterY = (trunkH * 1.75f) + tier * (1.85f * heightScale) + tierHalfH * 0.5f;

                            WorldObject canopy;
                            canopy.shape = SHAPE_PYRAMID;
                            canopy.position = glm::vec3(propX, tierCenterY, propZ);
                            canopy.scale = glm::vec3(tierRadius, tierHalfH, tierRadius);
                            canopy.rotationY = (float)(tier * 35) + hashFloat(cellX, cellZ, 505u) * 45.0f;
                            canopy.textureID = pineTextureID;
                            canopy.useTexture = true;
                            canopy.baseColor = (tier == 2)
                                ? glm::vec3(0.68f, 0.78f, 0.76f)  // Snow-dusted crown
                                : glm::vec3(0.32f, 0.52f, 0.40f); // Deep pine green
                            canopy.reflectivity = 0.0f;
                            chunk.objects.push_back(canopy);
                        }
                    } else if (spawnRoll < 0.74f) {
                        // Snow-capped forest boulder
                        float rx = 0.8f + hashFloat(cellX, cellZ, 606u) * 1.1f;
                        float ry = 0.5f + hashFloat(cellX, cellZ, 707u) * 0.7f;
                        float rz = 0.8f + hashFloat(cellX, cellZ, 808u) * 1.1f;

                        WorldObject boulder;
                        boulder.shape = SHAPE_BOX;
                        boulder.position = glm::vec3(propX, ry * 0.8f, propZ);
                        boulder.scale = glm::vec3(rx, ry, rz);
                        boulder.rotationY = hashFloat(cellX, cellZ, 909u) * 360.0f;
                        boulder.textureID = rockTextureID;
                        boulder.useTexture = true;
                        boulder.baseColor = glm::vec3(0.62f, 0.66f, 0.72f);
                        boulder.reflectivity = 0.0f;
                        chunk.objects.push_back(boulder);
                    }
                }
            }
        }
    }

    return chunk;
}

void ChunkManager::update(const glm::vec3& focusPosition) {
    int centerChunkX = (int)std::floor((focusPosition.x + chunkSize * 0.5f) / chunkSize);
    int centerChunkZ = (int)std::floor((focusPosition.z + chunkSize * 0.5f) / chunkSize);

    // 1. Unload chunks that fell outside viewRadius + 1
    std::map<std::pair<int, int>, WorldChunk>::iterator it = activeChunks.begin();
    while (it != activeChunks.end()) {
        int dx = std::abs(it->first.first - centerChunkX);
        int dz = std::abs(it->first.second - centerChunkZ);
        if (dx > viewRadius + 1 || dz > viewRadius + 1) {
            it = activeChunks.erase(it);
        } else {
            ++it;
        }
    }

    // 2. Generate any newly entered chunks inside viewRadius
    for (int cx = centerChunkX - viewRadius; cx <= centerChunkX + viewRadius; ++cx) {
        for (int cz = centerChunkZ - viewRadius; cz <= centerChunkZ + viewRadius; ++cz) {
            std::pair<int, int> key(cx, cz);
            if (activeChunks.find(key) == activeChunks.end()) {
                activeChunks[key] = generateChunk(cx, cz);
            }
        }
    }
}

void ChunkManager::render(GLuint gBufferProgramID, const glm::mat4& vpMatrix, const glm::vec3& cameraPos) const {
    (void)cameraPos;
    glUseProgram(gBufferProgramID);

    for (std::map<std::pair<int, int>, WorldChunk>::const_iterator it = activeChunks.begin();
         it != activeChunks.end(); ++it)
    {
        const WorldChunk& chunk = it->second;
        for (size_t i = 0; i < chunk.objects.size(); ++i) {
            const WorldObject& obj = chunk.objects[i];

            if (obj.shape == SHAPE_BOX) {
                boxMesh.render(
                    gBufferProgramID, vpMatrix, obj.position, obj.scale, obj.rotationY,
                    obj.textureID, obj.useTexture, obj.baseColor, obj.reflectivity
                );
            } else if (obj.shape == SHAPE_CYLINDER) {
                cylinderMesh.render(
                    gBufferProgramID, vpMatrix, obj.position, obj.scale, obj.rotationY,
                    obj.textureID, obj.useTexture, obj.baseColor, obj.reflectivity
                );
            } else if (obj.shape == SHAPE_PYRAMID) {
                pyramidMesh.render(
                    gBufferProgramID, vpMatrix, obj.position, obj.scale, obj.rotationY,
                    obj.textureID, obj.useTexture, obj.baseColor, obj.reflectivity
                );
            }
        }
    }
}

void ChunkManager::renderSkybox(GLuint gBufferProgramID, const glm::mat4& vpMatrix, const glm::vec3& cameraPos) const {
    glUseProgram(gBufferProgramID);
    skyboxMesh.render(gBufferProgramID, vpMatrix, cameraPos, 600.0f);
}

void ChunkManager::cleanup() {
    activeChunks.clear();

    boxMesh.cleanup();
    cylinderMesh.cleanup();
    pyramidMesh.cleanup();
    skyboxMesh.cleanup();

    glDeleteTextures(1, &snowTextureID);
    glDeleteTextures(1, &iceTextureID);
    glDeleteTextures(1, &barkTextureID);
    glDeleteTextures(1, &pineTextureID);
    glDeleteTextures(1, &rockTextureID);
}