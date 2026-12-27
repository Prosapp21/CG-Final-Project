#include "world/chunk_manager.h"

#include <stb/stb_image.h>
#define _USE_MATH_DEFINES
#include <math.h>
#include <cmath>

// Lighting, defined in main.cpp
extern glm::vec3 lightPosition;
extern glm::vec3 lightIntensity;

// ============================================================================
// Textures, Building, TubeBuilding, Tube, Pyramid and Skybox
// (Adapted from lab2_building.cpp for gbuffer.vert & gbuffer.frag)
// ============================================================================

// Loads a texture and sets it to repeat (GL_REPEAT) for tiling across large building surfaces
GLuint LoadTextureTileBox(const char *texture_file_path) {
    int w, h, channels;
    uint8_t* img = stbi_load(texture_file_path, &w, &h, &channels, 3);
    GLuint texture;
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
    } else {
        std::cout << "Failed to load texture " << texture_file_path << std::endl;
        unsigned char whitePixel[3] = {255, 255, 255};
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, 1, 1, 0, GL_RGB, GL_UNSIGNED_BYTE, whitePixel);
        glGenerateMipmap(GL_TEXTURE_2D);
    }
    stbi_image_free(img);

    return texture;
}

// Loads a texture and clamps it (GL_CLAMP_TO_EDGE) to prevent visible seams in the skybox
GLuint LoadTextureSkybox(const char *texture_file_path) {
    int w, h, channels;
    uint8_t* img = stbi_load(texture_file_path, &w, &h, &channels, 3);
    GLuint texture;
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);

    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    if (img) {
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, w, h, 0, GL_RGB, GL_UNSIGNED_BYTE, img);
    } else {
        std::cout << "Failed to load texture " << texture_file_path << std::endl;
        unsigned char nightPixel[3] = {15, 22, 42};
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, 1, 1, 0, GL_RGB, GL_UNSIGNED_BYTE, nightPixel);
    }
    stbi_image_free(img);

    return texture;
}

// -------------------
// GEOMETRY STRUCTURES
// -------------------

    void Building::initialize(glm::vec3 position, glm::vec3 scale, GLuint loadedFacadeTex, GLuint loadedRoofTex, GLuint loadedProgramID, float uvScaleU, float uvScaleV) {
        this->position = position;
        this->scale = scale;
        this->facadeTextureID = loadedFacadeTex;
        this->roofTextureID = loadedRoofTex;
        this->programID = loadedProgramID;

        glGenVertexArrays(1, &vertexArrayID);
        glBindVertexArray(vertexArrayID);

        glGenBuffers(1, &vertexBufferID);
        glBindBuffer(GL_ARRAY_BUFFER, vertexBufferID);
        glBufferData(GL_ARRAY_BUFFER, sizeof(vertex_buffer_data), vertex_buffer_data, GL_STATIC_DRAW);

        for (int i = 0; i < 72; ++i) color_buffer_data[i] = 1.0f;
        glGenBuffers(1, &colorBufferID);
        glBindBuffer(GL_ARRAY_BUFFER, colorBufferID);
        glBufferData(GL_ARRAY_BUFFER, sizeof(color_buffer_data), color_buffer_data, GL_STATIC_DRAW);

        for (int i = 0; i < 16; ++i) {
            uv_buffer_data[2*i] *= uvScaleU;
            uv_buffer_data[2*i+1] *= uvScaleV;
        }

        glGenBuffers(1, &uvBufferID);
        glBindBuffer(GL_ARRAY_BUFFER, uvBufferID);
        glBufferData(GL_ARRAY_BUFFER, sizeof(uv_buffer_data), uv_buffer_data, GL_STATIC_DRAW);

        glGenBuffers(1, &normalBufferID);
        glBindBuffer(GL_ARRAY_BUFFER, normalBufferID);
        glBufferData(GL_ARRAY_BUFFER, sizeof(normal_buffer_data), normal_buffer_data, GL_STATIC_DRAW);

        glGenBuffers(1, &indexBufferID);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, indexBufferID);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(index_buffer_data), index_buffer_data, GL_STATIC_DRAW);

        mvpMatrixID = glGetUniformLocation(programID, "MVP");
        modelMatrixID = glGetUniformLocation(programID, "Model");
        textureSamplerID = glGetUniformLocation(programID, "textureSampler");
        useTextureID = glGetUniformLocation(programID, "useTexture");
        baseColorID = glGetUniformLocation(programID, "baseColor");
        emissiveColorID = glGetUniformLocation(programID, "emissiveColor");
        materialReflectivityID = glGetUniformLocation(programID, "materialReflectivity");
    }

    void Building::render(glm::mat4 cameraMatrix) {
        glUseProgram(programID);
        glBindVertexArray(vertexArrayID);

        glEnableVertexAttribArray(0);
        glBindBuffer(GL_ARRAY_BUFFER, vertexBufferID);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 0, 0);

        glEnableVertexAttribArray(1);
        glBindBuffer(GL_ARRAY_BUFFER, uvBufferID);
        glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 0, 0);

        glEnableVertexAttribArray(2);
        glBindBuffer(GL_ARRAY_BUFFER, normalBufferID);
        glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, 0, 0);

        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, indexBufferID);

        glm::mat4 modelMatrix = glm::mat4(1.0f);
        modelMatrix = glm::translate(modelMatrix, position);
        if (rotationY != 0.0f) {
            modelMatrix = glm::rotate(modelMatrix, glm::radians(rotationY), glm::vec3(0.0f, 1.0f, 0.0f));
        }
        modelMatrix = glm::scale(modelMatrix, scale);

        glm::mat4 mvp = cameraMatrix * modelMatrix;
        glUniformMatrix4fv(mvpMatrixID, 1, GL_FALSE, &mvp[0][0]);
        glUniformMatrix4fv(modelMatrixID, 1, GL_FALSE, &modelMatrix[0][0]);

        glUniform1i(useTextureID, useTexture ? 1 : 0);
        glUniform3fv(baseColorID, 1, &baseColor[0]);
        glUniform3fv(emissiveColorID, 1, &emissiveColor[0]);
        glUniform1f(materialReflectivityID, reflectivity);

        glActiveTexture(GL_TEXTURE0);
        glUniform1i(textureSamplerID, 0);

        // Draw facade faces
        glBindTexture(GL_TEXTURE_2D, facadeTextureID);
        glDrawElements(GL_TRIANGLES, 24, GL_UNSIGNED_INT, (void*)0);

        // Draw top face (roof)
        glBindTexture(GL_TEXTURE_2D, roofTextureID);
        glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, (void*)(24 * sizeof(GLuint)));

        // Draw bottom face
        glBindTexture(GL_TEXTURE_2D, facadeTextureID);
        glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, (void*)(30 * sizeof(GLuint)));

        glDisableVertexAttribArray(0);
        glDisableVertexAttribArray(1);
        glDisableVertexAttribArray(2);
    }

    void Building::cleanup() {
        glDeleteBuffers(1, &vertexBufferID);
        glDeleteBuffers(1, &colorBufferID);
        glDeleteBuffers(1, &indexBufferID);
        glDeleteVertexArrays(1, &vertexArrayID);
        glDeleteBuffers(1, &uvBufferID);
        glDeleteBuffers(1, &normalBufferID);
    }

    void TubeBuilding::initialize(glm::vec3 pos, glm::vec3 sc, GLuint facadeTex, GLuint roofTex, GLuint prog, float uvScaleU, float uvScaleV) {
        position = pos; scale = sc;
        facadeTextureID = facadeTex; roofTextureID = roofTex; programID = prog;

        std::vector<GLfloat> v_data, c_data, uv_data, n_data;
        std::vector<GLuint> i_data;
        int segments = 16;

        // 1. Generate Sides
        for(int i = 0; i < segments; i++) {
            float a1 = (float)i / segments * 2.0f * (float)M_PI;
            float a2 = (float)(i+1) / segments * 2.0f * (float)M_PI;

            float x1 = cos(a1), z1 = sin(a1);
            float x2 = cos(a2), z2 = sin(a2);

            int start = v_data.size() / 3;

            v_data.insert(v_data.end(), {
                x1, -1.0f, z1,   x2, -1.0f, z2,   x2, 1.0f, z2,   x1, 1.0f, z1
            });

            float u1 = ((float)i / segments) * uvScaleU;
            float u2 = ((float)(i+1) / segments) * uvScaleU;
            uv_data.insert(uv_data.end(), {
                u1, 1.0f * uvScaleV,   u2, 1.0f * uvScaleV,   u2, 0.0f,   u1, 0.0f
            });

            n_data.insert(n_data.end(), {
                x1, 0.0f, z1,   x2, 0.0f, z2,   x2, 0.0f, z2,   x1, 0.0f, z1
            });

            for(int j=0; j<4; j++) c_data.insert(c_data.end(), {1.0f, 1.0f, 1.0f});

            i_data.insert(i_data.end(), {
                (GLuint)start, (GLuint)start+2, (GLuint)start+1,
                (GLuint)start, (GLuint)start+3, (GLuint)start+2
            });
        }
        numSideIndices = i_data.size();

        // 2. Generate Roof
        int topStartIdx = i_data.size();
        int topVStart = v_data.size() / 3;

        v_data.insert(v_data.end(), {0.0f, 1.0f, 0.0f});
        uv_data.insert(uv_data.end(), {0.5f, 0.5f});
        n_data.insert(n_data.end(), {0.0f, 1.0f, 0.0f});
        c_data.insert(c_data.end(), {1.0f, 1.0f, 1.0f});

        for(int i = 0; i <= segments; i++) {
            float a = (float)i / segments * 2.0f * (float)M_PI;
            float x = cos(a), z = sin(a);
            v_data.insert(v_data.end(), {x, 1.0f, z});
            uv_data.insert(uv_data.end(), {x*0.5f + 0.5f, z*0.5f + 0.5f});
            n_data.insert(n_data.end(), {0.0f, 1.0f, 0.0f});
            c_data.insert(c_data.end(), {1.0f, 1.0f, 1.0f});
        }

        for(int i = 0; i < segments; i++) {
            i_data.insert(i_data.end(), {
                (GLuint)topVStart,
                (GLuint)(topVStart + 1 + i + 1),
                (GLuint)(topVStart + 1 + i)
            });
        }
        numTopIndices = i_data.size() - topStartIdx;

        glGenVertexArrays(1, &vertexArrayID);
        glBindVertexArray(vertexArrayID);

        glGenBuffers(1, &vertexBufferID);
        glBindBuffer(GL_ARRAY_BUFFER, vertexBufferID);
        glBufferData(GL_ARRAY_BUFFER, v_data.size() * sizeof(GLfloat), v_data.data(), GL_STATIC_DRAW);

        glGenBuffers(1, &colorBufferID);
        glBindBuffer(GL_ARRAY_BUFFER, colorBufferID);
        glBufferData(GL_ARRAY_BUFFER, c_data.size() * sizeof(GLfloat), c_data.data(), GL_STATIC_DRAW);

        glGenBuffers(1, &uvBufferID);
        glBindBuffer(GL_ARRAY_BUFFER, uvBufferID);
        glBufferData(GL_ARRAY_BUFFER, uv_data.size() * sizeof(GLfloat), uv_data.data(), GL_STATIC_DRAW);

        glGenBuffers(1, &normalBufferID);
        glBindBuffer(GL_ARRAY_BUFFER, normalBufferID);
        glBufferData(GL_ARRAY_BUFFER, n_data.size() * sizeof(GLfloat), n_data.data(), GL_STATIC_DRAW);

        glGenBuffers(1, &indexBufferID);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, indexBufferID);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, i_data.size() * sizeof(GLuint), i_data.data(), GL_STATIC_DRAW);

        mvpMatrixID = glGetUniformLocation(programID, "MVP");
        modelMatrixID = glGetUniformLocation(programID, "Model");
        textureSamplerID = glGetUniformLocation(programID, "textureSampler");
        useTextureID = glGetUniformLocation(programID, "useTexture");
        baseColorID = glGetUniformLocation(programID, "baseColor");
        emissiveColorID = glGetUniformLocation(programID, "emissiveColor");
        materialReflectivityID = glGetUniformLocation(programID, "materialReflectivity");
    }

    void TubeBuilding::render(glm::mat4 cameraMatrix) {
        glUseProgram(programID);
        glBindVertexArray(vertexArrayID);

        glEnableVertexAttribArray(0); glBindBuffer(GL_ARRAY_BUFFER, vertexBufferID); glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 0, 0);
        glEnableVertexAttribArray(1); glBindBuffer(GL_ARRAY_BUFFER, uvBufferID); glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 0, 0);
        glEnableVertexAttribArray(2); glBindBuffer(GL_ARRAY_BUFFER, normalBufferID); glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, 0, 0);

        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, indexBufferID);

        glm::mat4 modelMatrix = glm::mat4(1.0f);
        modelMatrix = glm::translate(modelMatrix, position);
        if (rotationY != 0.0f) {
            modelMatrix = glm::rotate(modelMatrix, glm::radians(rotationY), glm::vec3(0.0f, 1.0f, 0.0f));
        }
        modelMatrix = glm::scale(modelMatrix, scale);

        glm::mat4 mvp = cameraMatrix * modelMatrix;
        glUniformMatrix4fv(mvpMatrixID, 1, GL_FALSE, &mvp[0][0]);
        glUniformMatrix4fv(modelMatrixID, 1, GL_FALSE, &modelMatrix[0][0]);

        glUniform1i(useTextureID, useTexture ? 1 : 0);
        glUniform3fv(baseColorID, 1, &baseColor[0]);
        glUniform3fv(emissiveColorID, 1, &emissiveColor[0]);
        glUniform1f(materialReflectivityID, reflectivity);

        glActiveTexture(GL_TEXTURE0);
        glUniform1i(textureSamplerID, 0);

        // Draw facade faces
        glBindTexture(GL_TEXTURE_2D, facadeTextureID);
        glDrawElements(GL_TRIANGLES, numSideIndices, GL_UNSIGNED_INT, (void*)0);

        // Draw roof faces
        glBindTexture(GL_TEXTURE_2D, roofTextureID);
        glDrawElements(GL_TRIANGLES, numTopIndices, GL_UNSIGNED_INT, (void*)(numSideIndices * sizeof(GLuint)));

        glDisableVertexAttribArray(0); glDisableVertexAttribArray(1); glDisableVertexAttribArray(2);
    }

    void TubeBuilding::cleanup() {
        glDeleteBuffers(1, &vertexBufferID); glDeleteBuffers(1, &colorBufferID); glDeleteBuffers(1, &indexBufferID);
        glDeleteVertexArrays(1, &vertexArrayID); glDeleteBuffers(1, &uvBufferID); glDeleteBuffers(1, &normalBufferID);
    }

    void Tube::initialize(glm::vec3 pos, glm::vec3 sc, GLuint tex, GLuint prog, glm::vec3 color) {
        position = pos; scale = sc; textureID = tex; programID = prog; baseColor = color;

        std::vector<GLfloat> v_data, c_data, uv_data, n_data;
        std::vector<GLuint> i_data;
        int segments = 8;

        // 1. Generate Sides
        for(int i = 0; i < segments; i++) {
            float a1 = (float)i / segments * 2.0f * (float)M_PI;
            float a2 = (float)(i+1) / segments * 2.0f * (float)M_PI;

            float x1 = cos(a1), z1 = sin(a1);
            float x2 = cos(a2), z2 = sin(a2);

            int start = v_data.size() / 3;

            v_data.insert(v_data.end(), {
                x1, -1.0f, z1,   x2, -1.0f, z2,   x2, 1.0f, z2,   x1, 1.0f, z1
            });

            uv_data.insert(uv_data.end(), {
                0.0f, 0.0f,   1.0f, 0.0f,   1.0f, 1.0f,   0.0f, 1.0f
            });

            n_data.insert(n_data.end(), {
                x1, 0.0f, z1,   x2, 0.0f, z2,   x2, 0.0f, z2,   x1, 0.0f, z1
            });

            for(int j=0; j<4; j++) c_data.insert(c_data.end(), {color.r, color.g, color.b});

            i_data.insert(i_data.end(), {
                (GLuint)start, (GLuint)start+2, (GLuint)start+1,
                (GLuint)start, (GLuint)start+3, (GLuint)start+2
            });
        }

        // 2. Generate Top Cap (Counter-Clockwise to face up)
        int topVStart = v_data.size() / 3;
        v_data.insert(v_data.end(), {0.0f, 1.0f, 0.0f});
        uv_data.insert(uv_data.end(), {0.5f, 0.5f});
        n_data.insert(n_data.end(), {0.0f, 1.0f, 0.0f});
        c_data.insert(c_data.end(), {color.r, color.g, color.b});

        for(int i = 0; i <= segments; i++) {
            float a = (float)i / segments * 2.0f * (float)M_PI;
            float x = cos(a), z = sin(a);
            v_data.insert(v_data.end(), {x, 1.0f, z});
            uv_data.insert(uv_data.end(), {x*0.5f + 0.5f, z*0.5f + 0.5f});
            n_data.insert(n_data.end(), {0.0f, 1.0f, 0.0f});
            c_data.insert(c_data.end(), {color.r, color.g, color.b});
        }

        for(int i = 0; i < segments; i++) {
            i_data.insert(i_data.end(), {
                (GLuint)topVStart,
                (GLuint)(topVStart + 1 + i + 1),
                (GLuint)(topVStart + 1 + i)
            });
        }

        // 3. Generate Bottom Cap (Clockwise to face down)
        int btmVStart = v_data.size() / 3;
        v_data.insert(v_data.end(), {0.0f, -1.0f, 0.0f});
        uv_data.insert(uv_data.end(), {0.5f, 0.5f});
        n_data.insert(n_data.end(), {0.0f, -1.0f, 0.0f});
        c_data.insert(c_data.end(), {color.r, color.g, color.b});

        for(int i = 0; i <= segments; i++) {
            float a = (float)i / segments * 2.0f * (float)M_PI;
            float x = cos(a), z = sin(a);
            v_data.insert(v_data.end(), {x, -1.0f, z});
            uv_data.insert(uv_data.end(), {x*0.5f + 0.5f, z*0.5f + 0.5f});
            n_data.insert(n_data.end(), {0.0f, -1.0f, 0.0f});
            c_data.insert(c_data.end(), {color.r, color.g, color.b});
        }

        for(int i = 0; i < segments; i++) {
            i_data.insert(i_data.end(), {
                (GLuint)btmVStart,
                (GLuint)(btmVStart + 1 + i),
                (GLuint)(btmVStart + 1 + i + 1)
            });
        }

        numIndices = i_data.size();

        glGenVertexArrays(1, &vertexArrayID);
        glBindVertexArray(vertexArrayID);

        glGenBuffers(1, &vertexBufferID);
        glBindBuffer(GL_ARRAY_BUFFER, vertexBufferID);
        glBufferData(GL_ARRAY_BUFFER, v_data.size() * sizeof(GLfloat), v_data.data(), GL_STATIC_DRAW);

        glGenBuffers(1, &colorBufferID);
        glBindBuffer(GL_ARRAY_BUFFER, colorBufferID);
        glBufferData(GL_ARRAY_BUFFER, c_data.size() * sizeof(GLfloat), c_data.data(), GL_STATIC_DRAW);

        glGenBuffers(1, &uvBufferID);
        glBindBuffer(GL_ARRAY_BUFFER, uvBufferID);
        glBufferData(GL_ARRAY_BUFFER, uv_data.size() * sizeof(GLfloat), uv_data.data(), GL_STATIC_DRAW);

        glGenBuffers(1, &normalBufferID);
        glBindBuffer(GL_ARRAY_BUFFER, normalBufferID);
        glBufferData(GL_ARRAY_BUFFER, n_data.size() * sizeof(GLfloat), n_data.data(), GL_STATIC_DRAW);

        glGenBuffers(1, &indexBufferID);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, indexBufferID);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, i_data.size() * sizeof(GLuint), i_data.data(), GL_STATIC_DRAW);

        mvpMatrixID = glGetUniformLocation(programID, "MVP");
        modelMatrixID = glGetUniformLocation(programID, "Model");
        textureSamplerID = glGetUniformLocation(programID, "textureSampler");
        useTextureID = glGetUniformLocation(programID, "useTexture");
        baseColorID = glGetUniformLocation(programID, "baseColor");
        emissiveColorID = glGetUniformLocation(programID, "emissiveColor");
        materialReflectivityID = glGetUniformLocation(programID, "materialReflectivity");
    }

    void Tube::render(glm::mat4 cameraMatrix) {
        glUseProgram(programID);
        glBindVertexArray(vertexArrayID);

        glEnableVertexAttribArray(0); glBindBuffer(GL_ARRAY_BUFFER, vertexBufferID); glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 0, 0);
        glEnableVertexAttribArray(1); glBindBuffer(GL_ARRAY_BUFFER, uvBufferID); glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 0, 0);
        glEnableVertexAttribArray(2); glBindBuffer(GL_ARRAY_BUFFER, normalBufferID); glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, 0, 0);

        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, indexBufferID);

        glm::mat4 modelMatrix = glm::mat4(1.0f);
        modelMatrix = glm::translate(modelMatrix, position);
        if (rotationY != 0.0f) {
            modelMatrix = glm::rotate(modelMatrix, glm::radians(rotationY), glm::vec3(0.0f, 1.0f, 0.0f));
        }
        modelMatrix = glm::scale(modelMatrix, scale);

        glm::mat4 mvp = cameraMatrix * modelMatrix;
        glUniformMatrix4fv(mvpMatrixID, 1, GL_FALSE, &mvp[0][0]);
        glUniformMatrix4fv(modelMatrixID, 1, GL_FALSE, &modelMatrix[0][0]);

        glUniform1i(useTextureID, useTexture ? 1 : 0);
        glUniform3fv(baseColorID, 1, &baseColor[0]);
        glUniform3fv(emissiveColorID, 1, &emissiveColor[0]);
        glUniform1f(materialReflectivityID, reflectivity);

        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, textureID);
        glUniform1i(textureSamplerID, 0);

        glDrawElements(GL_TRIANGLES, numIndices, GL_UNSIGNED_INT, (void*)0);

        glDisableVertexAttribArray(0); glDisableVertexAttribArray(1); glDisableVertexAttribArray(2);
    }

    void Tube::cleanup() {
        glDeleteBuffers(1, &vertexBufferID); glDeleteBuffers(1, &colorBufferID); glDeleteBuffers(1, &indexBufferID);
        glDeleteVertexArrays(1, &vertexArrayID); glDeleteBuffers(1, &uvBufferID); glDeleteBuffers(1, &normalBufferID);
    }

    void Pyramid::initialize(glm::vec3 pos, glm::vec3 sc, GLuint tex, GLuint prog) {
        position = pos; scale = sc; textureID = tex; programID = prog;

        for(int i=0; i<18; i++) {
            color_buffer_data[3*i] = 0.2f;
            color_buffer_data[3*i+1] = 0.6f;
            color_buffer_data[3*i+2] = 0.2f;
        }

        glGenVertexArrays(1, &vertexArrayID);
        glBindVertexArray(vertexArrayID);

        glGenBuffers(1, &vertexBufferID);
        glBindBuffer(GL_ARRAY_BUFFER, vertexBufferID);
        glBufferData(GL_ARRAY_BUFFER, sizeof(vertex_buffer_data), vertex_buffer_data, GL_STATIC_DRAW);

        glGenBuffers(1, &colorBufferID);
        glBindBuffer(GL_ARRAY_BUFFER, colorBufferID);
        glBufferData(GL_ARRAY_BUFFER, sizeof(color_buffer_data), color_buffer_data, GL_STATIC_DRAW);

        glGenBuffers(1, &uvBufferID);
        glBindBuffer(GL_ARRAY_BUFFER, uvBufferID);
        glBufferData(GL_ARRAY_BUFFER, sizeof(uv_buffer_data), uv_buffer_data, GL_STATIC_DRAW);

        glGenBuffers(1, &normalBufferID);
        glBindBuffer(GL_ARRAY_BUFFER, normalBufferID);
        glBufferData(GL_ARRAY_BUFFER, sizeof(normal_buffer_data), normal_buffer_data, GL_STATIC_DRAW);

        glGenBuffers(1, &indexBufferID);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, indexBufferID);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(index_buffer_data), index_buffer_data, GL_STATIC_DRAW);

        mvpMatrixID = glGetUniformLocation(programID, "MVP");
        modelMatrixID = glGetUniformLocation(programID, "Model");
        textureSamplerID = glGetUniformLocation(programID, "textureSampler");
        useTextureID = glGetUniformLocation(programID, "useTexture");
        baseColorID = glGetUniformLocation(programID, "baseColor");
        emissiveColorID = glGetUniformLocation(programID, "emissiveColor");
        materialReflectivityID = glGetUniformLocation(programID, "materialReflectivity");
    }

    void Pyramid::render(glm::mat4 cameraMatrix) {
        glUseProgram(programID);
        glBindVertexArray(vertexArrayID);

        glEnableVertexAttribArray(0); glBindBuffer(GL_ARRAY_BUFFER, vertexBufferID); glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 0, 0);
        glEnableVertexAttribArray(1); glBindBuffer(GL_ARRAY_BUFFER, uvBufferID); glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 0, 0);
        glEnableVertexAttribArray(2); glBindBuffer(GL_ARRAY_BUFFER, normalBufferID); glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, 0, 0);

        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, indexBufferID);

        glm::mat4 modelMatrix = glm::mat4(1.0f);
        modelMatrix = glm::translate(modelMatrix, position);
        if (rotationY != 0.0f) {
            modelMatrix = glm::rotate(modelMatrix, glm::radians(rotationY), glm::vec3(0.0f, 1.0f, 0.0f));
        }
        modelMatrix = glm::scale(modelMatrix, scale);

        glm::mat4 mvp = cameraMatrix * modelMatrix;
        glUniformMatrix4fv(mvpMatrixID, 1, GL_FALSE, &mvp[0][0]);
        glUniformMatrix4fv(modelMatrixID, 1, GL_FALSE, &modelMatrix[0][0]);

        glUniform1i(useTextureID, useTexture ? 1 : 0);
        glUniform3fv(baseColorID, 1, &baseColor[0]);
        glUniform3fv(emissiveColorID, 1, &emissiveColor[0]);
        glUniform1f(materialReflectivityID, reflectivity);

        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, textureID);
        glUniform1i(textureSamplerID, 0);

        glDrawElements(GL_TRIANGLES, 18, GL_UNSIGNED_INT, (void*)0);

        glDisableVertexAttribArray(0); glDisableVertexAttribArray(1); glDisableVertexAttribArray(2);
    }

    void Pyramid::cleanup() {
        glDeleteBuffers(1, &vertexBufferID); glDeleteBuffers(1, &colorBufferID); glDeleteBuffers(1, &indexBufferID);
        glDeleteVertexArrays(1, &vertexArrayID); glDeleteBuffers(1, &uvBufferID); glDeleteBuffers(1, &normalBufferID);
    }

    void Skybox::initialize(glm::vec3 position, glm::vec3 scale, GLuint loadedProgramID) {
       this->position = position;
       this->scale = scale;

       glGenVertexArrays(1, &vertexArrayID);
       glBindVertexArray(vertexArrayID);

       glGenBuffers(1, &vertexBufferID);
       glBindBuffer(GL_ARRAY_BUFFER, vertexBufferID);
       glBufferData(GL_ARRAY_BUFFER, sizeof(vertex_buffer_data), vertex_buffer_data, GL_STATIC_DRAW);

       for (int i = 0; i < 72; ++i) color_buffer_data[i] = 1.0f;
       glGenBuffers(1, &colorBufferID);
       glBindBuffer(GL_ARRAY_BUFFER, colorBufferID);
       glBufferData(GL_ARRAY_BUFFER, sizeof(color_buffer_data), color_buffer_data, GL_STATIC_DRAW);

       glGenBuffers(1, &uvBufferID);
       glBindBuffer(GL_ARRAY_BUFFER, uvBufferID);
       glBufferData(GL_ARRAY_BUFFER, sizeof(uv_buffer_data), uv_buffer_data, GL_STATIC_DRAW);

       glGenBuffers(1, &normalBufferID);
       glBindBuffer(GL_ARRAY_BUFFER, normalBufferID);
       glBufferData(GL_ARRAY_BUFFER, sizeof(normal_buffer_data), normal_buffer_data, GL_STATIC_DRAW);

       glGenBuffers(1, &indexBufferID);
       glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, indexBufferID);
       glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(index_buffer_data), index_buffer_data, GL_STATIC_DRAW);

       programID = loadedProgramID;
       mvpMatrixID = glGetUniformLocation(programID, "MVP");
       modelMatrixID = glGetUniformLocation(programID, "Model");

       textureID = LoadTextureSkybox("../assets/textures/sky.png");
       textureSamplerID = glGetUniformLocation(programID, "textureSampler");
       useTextureID = glGetUniformLocation(programID, "useTexture");
       baseColorID = glGetUniformLocation(programID, "baseColor");
       emissiveColorID = glGetUniformLocation(programID, "emissiveColor");
       materialReflectivityID = glGetUniformLocation(programID, "materialReflectivity");
    }

    void Skybox::render(glm::mat4 cameraMatrix) {
       glDepthMask(GL_FALSE);
       glUseProgram(programID);
       glBindVertexArray(vertexArrayID);

       glEnableVertexAttribArray(0); glBindBuffer(GL_ARRAY_BUFFER, vertexBufferID); glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 0, 0);
       glEnableVertexAttribArray(1); glBindBuffer(GL_ARRAY_BUFFER, uvBufferID); glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 0, 0);
       glEnableVertexAttribArray(2); glBindBuffer(GL_ARRAY_BUFFER, normalBufferID); glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, 0, 0);

       glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, indexBufferID);

       glm::mat4 modelMatrix = glm::mat4(1.0f);
       modelMatrix = glm::translate(modelMatrix, position);
       modelMatrix = glm::scale(modelMatrix, scale);

       glm::mat4 mvp = cameraMatrix * modelMatrix;
       glUniformMatrix4fv(mvpMatrixID, 1, GL_FALSE, &mvp[0][0]);
       glUniformMatrix4fv(modelMatrixID, 1, GL_FALSE, &modelMatrix[0][0]);

       glm::vec3 skyTint(0.15f, 0.22f, 0.38f);
       glm::vec3 skyAmbient(0.02f, 0.04f, 0.08f);
       glUniform1i(useTextureID, 1);
       glUniform3fv(baseColorID, 1, &skyTint[0]);
       glUniform3fv(emissiveColorID, 1, &skyAmbient[0]);
       glUniform1f(materialReflectivityID, 0.0f);

       glActiveTexture(GL_TEXTURE0);
       glBindTexture(GL_TEXTURE_2D, textureID);
       glUniform1i(textureSamplerID, 0);

       glDrawElements(GL_TRIANGLES, 36, GL_UNSIGNED_INT, (void*)0);

       glDisableVertexAttribArray(0); glDisableVertexAttribArray(1); glDisableVertexAttribArray(2);
       glDepthMask(GL_TRUE);
    }

    void Skybox::cleanup() {
       glDeleteBuffers(1, &vertexBufferID); glDeleteBuffers(1, &colorBufferID); glDeleteBuffers(1, &uvBufferID);
       glDeleteBuffers(1, &indexBufferID); glDeleteVertexArrays(1, &vertexArrayID); glDeleteBuffers(1, &normalBufferID); glDeleteTextures(1, &textureID);
    }

// --------------------------------
// INFINITE PROCEDURAL CHUNK SYSTEM
// --------------------------------

    void ChunkManager::initialize() {
        // Load Shaders and Textures
        sharedProgramID = LoadShadersFromFile("../src/shaders/gbuffer.vert", "../src/shaders/gbuffer.frag");

        snowTextureID = LoadTextureTileBox("../assets/textures/snow.jpg");
        iceTextureID = LoadTextureTileBox("../assets/textures/ice.jpg");
        barkTextureID = LoadTextureTileBox("../assets/textures/bark.jpg");
        leavesTextureID = LoadTextureTileBox("../assets/textures/leaves.jpg");
        stoneTextureID = LoadTextureTileBox("../assets/textures/stone.jpg");

        // Initialize canonical Lab 2 meshes once for instanced chunk rendering
        sharedBox.initialize(glm::vec3(0.0f), glm::vec3(1.0f), snowTextureID, snowTextureID, sharedProgramID, 1.0f, 1.0f);
        sharedTrunk.initialize(glm::vec3(0.0f), glm::vec3(1.0f), barkTextureID, sharedProgramID);
        sharedCanopy.initialize(glm::vec3(0.0f), glm::vec3(1.0f), leavesTextureID, sharedProgramID);

        skybox.initialize(glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3(500.0f, 500.0f, 500.0f), sharedProgramID);

        update(glm::vec3(0.0f, 0.0f, 0.0f));
    }

    float ChunkManager::getLakeCenterX(float worldZ) const {
        return std::sin(worldZ * 0.03f) * 24.0f - 15.0f;
    }

    float ChunkManager::hashChance(int x, int z, int seed) const {
        unsigned int h = (unsigned int)(x * 374761393) + (unsigned int)(z * 668265263) + (unsigned int)(seed * 1442695041);
        h = (h ^ (h >> 13)) * 1274126177u;
        h = h ^ (h >> 16);
        return (float)(h & 0x00FFFFFF) / (float)0x01000000;
    }

    std::vector<WorldObject> ChunkManager::generateChunk(int cx, int cz) {
        std::vector<WorldObject> objects;

        // Subdivide each 30x30 chunk into 3x3 sub-tiles (10x10 each)
        for (int sx = -1; sx <= 1; ++sx) {
            for (int sz = -1; sz <= 1; ++sz) {
                glm::vec3 tilePos(cx * tileSpacing + sx * 10.0f, 0.0f, cz * tileSpacing + sz * 10.0f);
                int gx = cx * 3 + sx;
                int gz = cz * 3 + sz;

                float distToLake = std::abs(tilePos.x - getLakeCenterX(tilePos.z));

                // Frozen lake channel (reflective ice surface at Y = -0.05f, reflectivity = 0.85f)
                if (distToLake < 12.0f) {
                    WorldObject iceTile;
                    iceTile.type = 0;
                    iceTile.position = glm::vec3(tilePos.x, -5.05f, tilePos.z);
                    iceTile.scale = glm::vec3(5.0f, 5.0f, 5.0f);
                    iceTile.rotationY = 0.0f;
                    iceTile.facadeTextureID = stoneTextureID;
                    iceTile.roofTextureID = iceTextureID;
                    iceTile.baseColor = glm::vec3(0.75f, 0.88f, 0.98f);
                    iceTile.reflectivity = 0.85f;
                    objects.push_back(iceTile);
                    continue;
                }

                // Thickened Snowy Ground Tile (Y = -5.0f to 0.0f, matching Lab 2's groundTile)
                WorldObject groundTile;
                groundTile.type = 0;
                groundTile.position = glm::vec3(tilePos.x, -5.0f, tilePos.z);
                groundTile.scale = glm::vec3(5.0f, 5.0f, 5.0f);
                groundTile.rotationY = 0.0f;
                groundTile.facadeTextureID = stoneTextureID;
                groundTile.roofTextureID = snowTextureID;
                groundTile.baseColor = glm::vec3(0.95f, 0.97f, 1.0f);
                groundTile.reflectivity = 0.0f;
                objects.push_back(groundTile);

                // Keep lakeside trail clear near the shore (distToLake between 12 and 17)
                if (distToLake < 17.0f) {
                    continue;
                }

                float emptyChance = hashChance(gx, gz, 11);
                float offsetX = (hashChance(gx, gz, 22) - 0.5f) * 4.5f;
                float offsetZ = (hashChance(gx, gz, 33) - 0.5f) * 4.5f;
                float propX = tilePos.x + offsetX;
                float propZ = tilePos.z + offsetZ;

                if (emptyChance < 0.62f) {
                    // Pine tree adapted directly from Lab 2's Tube trunk + Pyramid canopy
                    float treeScale = 0.85f + hashChance(gx, gz, 44) * 0.7f;

                    WorldObject trunk;
                    trunk.type = 1;
                    trunk.position = glm::vec3(propX, 2.0f * treeScale, propZ);
                    trunk.scale = glm::vec3(0.45f * treeScale, 2.0f * treeScale, 0.45f * treeScale);
                    trunk.rotationY = 0.0f;
                    trunk.facadeTextureID = barkTextureID;
                    trunk.roofTextureID = barkTextureID;
                    trunk.baseColor = glm::vec3(0.45f, 0.30f, 0.18f);
                    trunk.reflectivity = 0.0f;
                    objects.push_back(trunk);

                    // Lower and upper snowy pine canopies
                    WorldObject canopyBottom;
                    canopyBottom.type = 2;
                    canopyBottom.position = glm::vec3(propX, 6.2f * treeScale, propZ);
                    canopyBottom.scale = glm::vec3(2.8f * treeScale, 3.2f * treeScale, 2.8f * treeScale);
                    canopyBottom.rotationY = hashChance(gx, gz, 55) * 90.0f;
                    canopyBottom.facadeTextureID = leavesTextureID;
                    canopyBottom.roofTextureID = leavesTextureID;
                    canopyBottom.baseColor = glm::vec3(0.35f, 0.55f, 0.42f);
                    canopyBottom.reflectivity = 0.0f;
                    objects.push_back(canopyBottom);

                    WorldObject canopyTop;
                    canopyTop.type = 2;
                    canopyTop.position = glm::vec3(propX, 9.2f * treeScale, propZ);
                    canopyTop.scale = glm::vec3(2.0f * treeScale, 2.6f * treeScale, 2.0f * treeScale);
                    canopyTop.rotationY = canopyBottom.rotationY + 45.0f;
                    canopyTop.facadeTextureID = leavesTextureID;
                    canopyTop.roofTextureID = leavesTextureID;
                    canopyTop.baseColor = glm::vec3(0.75f, 0.85f, 0.84f);
                    canopyTop.reflectivity = 0.0f;
                    objects.push_back(canopyTop);
                } else if (emptyChance < 0.78f) {
                    // Snow-covered forest rock (using Lab 2's Building box)
                    float rx = 0.8f + hashChance(gx, gz, 66) * 1.1f;
                    float ry = 0.5f + hashChance(gx, gz, 77) * 0.6f;
                    float rz = 0.8f + hashChance(gx, gz, 88) * 1.1f;

                    WorldObject rock;
                    rock.type = 0;
                    rock.position = glm::vec3(propX, ry * 0.8f, propZ);
                    rock.scale = glm::vec3(rx, ry, rz);
                    rock.rotationY = hashChance(gx, gz, 99) * 360.0f;
                    rock.facadeTextureID = stoneTextureID;
                    rock.roofTextureID = snowTextureID;
                    rock.baseColor = glm::vec3(0.72f, 0.76f, 0.82f);
                    rock.reflectivity = 0.0f;
                    objects.push_back(rock);
                }
            }
        }

        return objects;
    }

    void ChunkManager::update(glm::vec3 playerPos) {
        int currentChunkX = (int)std::floor((playerPos.x + tileSpacing * 0.5f) / tileSpacing);
        int currentChunkZ = (int)std::floor((playerPos.z + tileSpacing * 0.5f) / tileSpacing);

        // Remove chunks out of range
        std::map<std::pair<int, int>, std::vector<WorldObject>>::iterator it = activeChunks.begin();
        while (it != activeChunks.end()) {
            if (std::abs(it->first.first - currentChunkX) > chunkRadius + 1 ||
                std::abs(it->first.second - currentChunkZ) > chunkRadius + 1) {
                it = activeChunks.erase(it);
            } else {
                ++it;
            }
        }

        // Generate newly entered chunks around playerPos
        for (int x = currentChunkX - chunkRadius; x <= currentChunkX + chunkRadius; ++x) {
            for (int z = currentChunkZ - chunkRadius; z <= currentChunkZ + chunkRadius; ++z) {
                std::pair<int, int> key(x, z);
                if (activeChunks.find(key) == activeChunks.end()) {
                    activeChunks[key] = generateChunk(x, z);
                }
            }
        }
    }

    // Moves the character out of tree trunks and rocks, each of them counts as a circle on the ground
    glm::vec3 ChunkManager::resolveCollisions(glm::vec3 playerPos, float playerRadius) {
        for (std::map<std::pair<int, int>, std::vector<WorldObject>>::iterator it = activeChunks.begin();
             it != activeChunks.end(); ++it) {
            std::vector<WorldObject>& objects = it->second;
            for (size_t i = 0; i < objects.size(); ++i) {
                WorldObject& obj = objects[i];

                // The canopies are above the character, and the ground and ice tiles are below it
                if (obj.type == 2 || obj.position.y < 0.0f) {
                    continue;
                }

                glm::vec3 direction = playerPos - obj.position;
                direction.y = 0.0f;
                float distance = glm::length(direction);
                float minDistance = glm::max(obj.scale.x, obj.scale.z) + playerRadius;

                if (distance < minDistance) {
                    playerPos += glm::normalize(direction) * (minDistance - distance);
                }
            }
        }
        return playerPos;
    }

    void ChunkManager::render(glm::mat4 vp, glm::vec3 eye_center) {
        // Set light data, all the objects below use the same shaders
        glUseProgram(sharedProgramID);
        glUniform3fv(glGetUniformLocation(sharedProgramID, "cameraPos"), 1, &eye_center[0]);
        glUniform3fv(glGetUniformLocation(sharedProgramID, "lightPosition"), 1, &lightPosition[0]);
        glUniform3fv(glGetUniformLocation(sharedProgramID, "lightIntensity"), 1, &lightIntensity[0]);

        skybox.position = eye_center;
        skybox.render(vp);

        for (std::map<std::pair<int, int>, std::vector<WorldObject>>::iterator it = activeChunks.begin();
             it != activeChunks.end(); ++it) {
            std::vector<WorldObject>& objects = it->second;
            for (size_t i = 0; i < objects.size(); ++i) {
                WorldObject& obj = objects[i];
                if (obj.type == 0) {
                    sharedBox.position = obj.position;
                    sharedBox.scale = obj.scale;
                    sharedBox.rotationY = obj.rotationY;
                    sharedBox.facadeTextureID = obj.facadeTextureID;
                    sharedBox.roofTextureID = obj.roofTextureID;
                    sharedBox.baseColor = obj.baseColor;
                    sharedBox.reflectivity = obj.reflectivity;
                    sharedBox.render(vp);
                } else if (obj.type == 1) {
                    sharedTrunk.position = obj.position;
                    sharedTrunk.scale = obj.scale;
                    sharedTrunk.rotationY = obj.rotationY;
                    sharedTrunk.textureID = obj.facadeTextureID;
                    sharedTrunk.baseColor = obj.baseColor;
                    sharedTrunk.reflectivity = obj.reflectivity;
                    sharedTrunk.render(vp);
                } else if (obj.type == 2) {
                    sharedCanopy.position = obj.position;
                    sharedCanopy.scale = obj.scale;
                    sharedCanopy.rotationY = obj.rotationY;
                    sharedCanopy.textureID = obj.facadeTextureID;
                    sharedCanopy.baseColor = obj.baseColor;
                    sharedCanopy.reflectivity = obj.reflectivity;
                    sharedCanopy.render(vp);
                }
            }
        }
    }

    void ChunkManager::cleanup() {
        activeChunks.clear();

        skybox.cleanup();
        sharedBox.cleanup();
        sharedTrunk.cleanup();
        sharedCanopy.cleanup();

        glDeleteProgram(sharedProgramID);
        glDeleteTextures(1, &snowTextureID);
        glDeleteTextures(1, &iceTextureID);
        glDeleteTextures(1, &barkTextureID);
        glDeleteTextures(1, &leavesTextureID);
        glDeleteTextures(1, &stoneTextureID);
    }