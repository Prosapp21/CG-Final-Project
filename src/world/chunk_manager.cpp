#include <glad/gl.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include <render/shader.h>

#define STB_IMAGE_IMPLEMENTATION
#include <stb/stb_image.h>

#include <vector>
#include <iostream>
#define _USE_MATH_DEFINES
#include <math.h>

// Window and Input Globals
static GLFWwindow *window;
static void key_callback(GLFWwindow *window, int key, int scancode, int action, int mode);

// OpenGL Camera View Parameters
static glm::vec3 eye_center;
static glm::vec3 lookat(0, 0, 0);
static glm::vec3 up(0, 1, 0);

// View Control Variables
static float viewAzimuth = 0.f;
static float viewPolar = 0.f;
static float viewDistance = 300.0f;

// Loads a texture and sets it to repeat (GL_REPEAT) for tiling across large building surfaces
static GLuint LoadTextureTileBox(const char *texture_file_path) {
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
    }
    stbi_image_free(img);

    return texture;
}

// Loads a texture and clamps it (GL_CLAMP_TO_EDGE) to prevent visible seams in the skybox
static GLuint LoadTextureSkybox(const char *texture_file_path) {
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
    }
    stbi_image_free(img);

    return texture;
}

// -------------------
// GEOMETRY STRUCTURES
// -------------------

// Standard cubic building utilizing predefined canonical vertex, color, and UV arrays
struct Building {
    glm::vec3 position;
    glm::vec3 scale;

    GLfloat vertex_buffer_data[72] = {
        -1.0f, -1.0f, 1.0f, 1.0f, -1.0f, 1.0f, 1.0f, 1.0f, 1.0f, -1.0f, 1.0f, 1.0f,    // Front
        1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, 1.0f, -1.0f, 1.0f, 1.0f, -1.0f,  // Back
        -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, 1.0f, -1.0f, 1.0f, 1.0f, -1.0f, 1.0f, -1.0f,  // Left
        1.0f, -1.0f, 1.0f, 1.0f, -1.0f, -1.0f, 1.0f, 1.0f, -1.0f, 1.0f, 1.0f, 1.0f,    // Right
        -1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, -1.0f, -1.0f, 1.0f, -1.0f,    // Top
        -1.0f, -1.0f, -1.0f, 1.0f, -1.0f, -1.0f, 1.0f, -1.0f, 1.0f, -1.0f, -1.0f, 1.0f   // Bottom
    };

    GLfloat color_buffer_data[72];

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

    GLuint vertexArrayID, vertexBufferID, indexBufferID, colorBufferID, uvBufferID;
    GLuint facadeTextureID, roofTextureID;
    GLuint mvpMatrixID, textureSamplerID, programID;

    void initialize(glm::vec3 position, glm::vec3 scale, GLuint loadedFacadeTex, GLuint loadedRoofTex, GLuint loadedProgramID, float uvScaleU = 1.0f, float uvScaleV = 5.0f) {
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

        glGenBuffers(1, &indexBufferID);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, indexBufferID);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(index_buffer_data), index_buffer_data, GL_STATIC_DRAW);

        mvpMatrixID = glGetUniformLocation(programID, "MVP");
        textureSamplerID = glGetUniformLocation(programID, "textureSampler");
    }

    void render(glm::mat4 cameraMatrix) {
        glUseProgram(programID);

        glEnableVertexAttribArray(0);
        glBindBuffer(GL_ARRAY_BUFFER, vertexBufferID);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 0, 0);

        glEnableVertexAttribArray(1);
        glBindBuffer(GL_ARRAY_BUFFER, colorBufferID);
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 0, 0);

        glEnableVertexAttribArray(2);
        glBindBuffer(GL_ARRAY_BUFFER, uvBufferID);
        glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 0, 0);

        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, indexBufferID);

        glm::mat4 modelMatrix = glm::mat4(1.0f);
        modelMatrix = glm::translate(modelMatrix, position);
        modelMatrix = glm::scale(modelMatrix, scale);

        glm::mat4 mvp = cameraMatrix * modelMatrix;
        glUniformMatrix4fv(mvpMatrixID, 1, GL_FALSE, &mvp[0][0]);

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

    void cleanup() {
        glDeleteBuffers(1, &vertexBufferID);
        glDeleteBuffers(1, &colorBufferID);
        glDeleteBuffers(1, &indexBufferID);
        glDeleteVertexArrays(1, &vertexArrayID);
        glDeleteBuffers(1, &uvBufferID);
    }
};

// Procedurally generated cylindrical building with distinct facade and roof textures
struct TubeBuilding {
    glm::vec3 position;
    glm::vec3 scale;
    GLuint vertexArrayID, vertexBufferID, indexBufferID, colorBufferID, uvBufferID;
    GLuint facadeTextureID, roofTextureID;
    GLuint mvpMatrixID, textureSamplerID, programID;
    int numSideIndices, numTopIndices;

    void initialize(glm::vec3 pos, glm::vec3 sc, GLuint facadeTex, GLuint roofTex, GLuint prog, float uvScaleU = 1.0f, float uvScaleV = 5.0f) {
        position = pos; scale = sc;
        facadeTextureID = facadeTex; roofTextureID = roofTex; programID = prog;

        std::vector<GLfloat> v_data, c_data, uv_data;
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
        c_data.insert(c_data.end(), {1.0f, 1.0f, 1.0f});

        for(int i = 0; i <= segments; i++) {
            float a = (float)i / segments * 2.0f * (float)M_PI;
            float x = cos(a), z = sin(a);
            v_data.insert(v_data.end(), {x, 1.0f, z});
            uv_data.insert(uv_data.end(), {x*0.5f + 0.5f, z*0.5f + 0.5f});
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

        glGenBuffers(1, &indexBufferID);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, indexBufferID);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, i_data.size() * sizeof(GLuint), i_data.data(), GL_STATIC_DRAW);

        mvpMatrixID = glGetUniformLocation(programID, "MVP");
        textureSamplerID = glGetUniformLocation(programID, "textureSampler");
    }

    void render(glm::mat4 cameraMatrix) {
        glUseProgram(programID);

        glEnableVertexAttribArray(0); glBindBuffer(GL_ARRAY_BUFFER, vertexBufferID); glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 0, 0);
        glEnableVertexAttribArray(1); glBindBuffer(GL_ARRAY_BUFFER, colorBufferID); glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 0, 0);
        glEnableVertexAttribArray(2); glBindBuffer(GL_ARRAY_BUFFER, uvBufferID); glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 0, 0);

        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, indexBufferID);

        glm::mat4 modelMatrix = glm::mat4(1.0f);
        modelMatrix = glm::translate(modelMatrix, position);
        modelMatrix = glm::scale(modelMatrix, scale);

        glm::mat4 mvp = cameraMatrix * modelMatrix;
        glUniformMatrix4fv(mvpMatrixID, 1, GL_FALSE, &mvp[0][0]);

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

    void cleanup() {
        glDeleteBuffers(1, &vertexBufferID); glDeleteBuffers(1, &colorBufferID); glDeleteBuffers(1, &indexBufferID);
        glDeleteVertexArrays(1, &vertexArrayID); glDeleteBuffers(1, &uvBufferID);
    }
};

// Generate cylinder (with top and bottom caps) used for trees and fountain structures
struct Tube {
    glm::vec3 position;
    glm::vec3 scale;
    GLuint vertexArrayID, vertexBufferID, indexBufferID, colorBufferID, uvBufferID, textureID;
    GLuint mvpMatrixID, textureSamplerID, programID;
    int numIndices;

    void initialize(glm::vec3 pos, glm::vec3 sc, GLuint tex, GLuint prog, glm::vec3 color = glm::vec3(0.4f, 0.25f, 0.1f)) {
        position = pos; scale = sc; textureID = tex; programID = prog;

        std::vector<GLfloat> v_data, c_data, uv_data;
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
        c_data.insert(c_data.end(), {color.r, color.g, color.b});

        for(int i = 0; i <= segments; i++) {
            float a = (float)i / segments * 2.0f * (float)M_PI;
            float x = cos(a), z = sin(a);
            v_data.insert(v_data.end(), {x, 1.0f, z});
            uv_data.insert(uv_data.end(), {x*0.5f + 0.5f, z*0.5f + 0.5f});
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
        c_data.insert(c_data.end(), {color.r, color.g, color.b});

        for(int i = 0; i <= segments; i++) {
            float a = (float)i / segments * 2.0f * (float)M_PI;
            float x = cos(a), z = sin(a);
            v_data.insert(v_data.end(), {x, -1.0f, z});
            uv_data.insert(uv_data.end(), {x*0.5f + 0.5f, z*0.5f + 0.5f});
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

        glGenBuffers(1, &indexBufferID);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, indexBufferID);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, i_data.size() * sizeof(GLuint), i_data.data(), GL_STATIC_DRAW);

        mvpMatrixID = glGetUniformLocation(programID, "MVP");
        textureSamplerID = glGetUniformLocation(programID, "textureSampler");
    }

    void render(glm::mat4 cameraMatrix) {
        glUseProgram(programID);

        glEnableVertexAttribArray(0); glBindBuffer(GL_ARRAY_BUFFER, vertexBufferID); glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 0, 0);
        glEnableVertexAttribArray(1); glBindBuffer(GL_ARRAY_BUFFER, colorBufferID); glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 0, 0);
        glEnableVertexAttribArray(2); glBindBuffer(GL_ARRAY_BUFFER, uvBufferID); glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 0, 0);

        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, indexBufferID);

        glm::mat4 modelMatrix = glm::mat4(1.0f);
        modelMatrix = glm::translate(modelMatrix, position);
        modelMatrix = glm::scale(modelMatrix, scale);

        glm::mat4 mvp = cameraMatrix * modelMatrix;
        glUniformMatrix4fv(mvpMatrixID, 1, GL_FALSE, &mvp[0][0]);

        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, textureID);
        glUniform1i(textureSamplerID, 0);

        glDrawElements(GL_TRIANGLES, numIndices, GL_UNSIGNED_INT, (void*)0);

        glDisableVertexAttribArray(0); glDisableVertexAttribArray(1); glDisableVertexAttribArray(2);
    }

    void cleanup() {
        glDeleteBuffers(1, &vertexBufferID); glDeleteBuffers(1, &colorBufferID); glDeleteBuffers(1, &indexBufferID);
        glDeleteVertexArrays(1, &vertexArrayID); glDeleteBuffers(1, &uvBufferID);
    }
};

// Generate pyramid used for tree tops
struct Pyramid {
    glm::vec3 position;
    glm::vec3 scale;
    GLuint vertexArrayID, vertexBufferID, indexBufferID, colorBufferID, uvBufferID, textureID;
    GLuint mvpMatrixID, textureSamplerID, programID;

    GLfloat vertex_buffer_data[54] = {
        0.0f, 1.0f, 0.0f,  -1.0f, -1.0f, 1.0f,  1.0f, -1.0f, 1.0f,
        0.0f, 1.0f, 0.0f,  1.0f, -1.0f, 1.0f,   1.0f, -1.0f, -1.0f,
        0.0f, 1.0f, 0.0f,  1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f,
        0.0f, 1.0f, 0.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, 1.0f,
        -1.0f, -1.0f, 1.0f,  1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f,
        -1.0f, -1.0f, 1.0f,  1.0f, -1.0f, 1.0f,   1.0f, -1.0f, -1.0f
    };

    GLfloat color_buffer_data[54];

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

    void initialize(glm::vec3 pos, glm::vec3 sc, GLuint tex, GLuint prog) {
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

        glGenBuffers(1, &indexBufferID);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, indexBufferID);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(index_buffer_data), index_buffer_data, GL_STATIC_DRAW);

        mvpMatrixID = glGetUniformLocation(programID, "MVP");
        textureSamplerID = glGetUniformLocation(programID, "textureSampler");
    }

    void render(glm::mat4 cameraMatrix) {
        glUseProgram(programID);

        glEnableVertexAttribArray(0); glBindBuffer(GL_ARRAY_BUFFER, vertexBufferID); glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 0, 0);
        glEnableVertexAttribArray(1); glBindBuffer(GL_ARRAY_BUFFER, colorBufferID); glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 0, 0);
        glEnableVertexAttribArray(2); glBindBuffer(GL_ARRAY_BUFFER, uvBufferID); glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 0, 0);

        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, indexBufferID);

        glm::mat4 modelMatrix = glm::mat4(1.0f);
        modelMatrix = glm::translate(modelMatrix, position);
        modelMatrix = glm::scale(modelMatrix, scale);

        glm::mat4 mvp = cameraMatrix * modelMatrix;
        glUniformMatrix4fv(mvpMatrixID, 1, GL_FALSE, &mvp[0][0]);

        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, textureID);
        glUniform1i(textureSamplerID, 0);

        glDrawElements(GL_TRIANGLES, 18, GL_UNSIGNED_INT, (void*)0);

        glDisableVertexAttribArray(0); glDisableVertexAttribArray(1); glDisableVertexAttribArray(2);
    }

    void cleanup() {
        glDeleteBuffers(1, &vertexBufferID); glDeleteBuffers(1, &colorBufferID); glDeleteBuffers(1, &indexBufferID);
        glDeleteVertexArrays(1, &vertexArrayID); glDeleteBuffers(1, &uvBufferID);
    }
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

    GLuint vertexArrayID, vertexBufferID, indexBufferID, colorBufferID, uvBufferID, textureID;
    GLuint mvpMatrixID, textureSamplerID, programID;

    void initialize(glm::vec3 position, glm::vec3 scale, GLuint loadedProgramID) {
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

       glGenBuffers(1, &indexBufferID);
       glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, indexBufferID);
       glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(index_buffer_data), index_buffer_data, GL_STATIC_DRAW);

       programID = loadedProgramID;
       mvpMatrixID = glGetUniformLocation(programID, "MVP");

       textureID = LoadTextureSkybox("../lab2/sky.png");
       textureSamplerID = glGetUniformLocation(programID, "textureSampler");
    }

    void render(glm::mat4 cameraMatrix) {
       glUseProgram(programID);

       glEnableVertexAttribArray(0); glBindBuffer(GL_ARRAY_BUFFER, vertexBufferID); glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 0, 0);
       glEnableVertexAttribArray(1); glBindBuffer(GL_ARRAY_BUFFER, colorBufferID); glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 0, 0);
       glEnableVertexAttribArray(2); glBindBuffer(GL_ARRAY_BUFFER, uvBufferID); glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 0, 0);

       glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, indexBufferID);

       glm::mat4 modelMatrix = glm::mat4(1.0f);
       modelMatrix = glm::translate(modelMatrix, position);
       modelMatrix = glm::scale(modelMatrix, scale);

       glm::mat4 mvp = cameraMatrix * modelMatrix;
       glUniformMatrix4fv(mvpMatrixID, 1, GL_FALSE, &mvp[0][0]);

       glActiveTexture(GL_TEXTURE0);
       glBindTexture(GL_TEXTURE_2D, textureID);
       glUniform1i(textureSamplerID, 0);

       glDrawElements(GL_TRIANGLES, 36, GL_UNSIGNED_INT, (void*)0);

       glDisableVertexAttribArray(0); glDisableVertexAttribArray(1); glDisableVertexAttribArray(2);
    }

    void cleanup() {
       glDeleteBuffers(1, &vertexBufferID); glDeleteBuffers(1, &colorBufferID); glDeleteBuffers(1, &uvBufferID);
       glDeleteBuffers(1, &indexBufferID); glDeleteVertexArrays(1, &vertexArrayID); glDeleteTextures(1, &textureID);
    }
};

// ----------------
// MAIN APPLICATION
// ----------------

int main(void)
{
    // 1. Initialize GLFW and OpenGL Context
    if (!glfwInit())
    {
        std::cerr << "Failed to initialize GLFW." << std::endl;
        return -1;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    window = glfwCreateWindow(1024, 768, "Lab 2", NULL, NULL);
    if (window == NULL)
    {
        std::cerr << "Failed to open a GLFW window." << std::endl;
        glfwTerminate();
        return -1;
    }
    glfwMakeContextCurrent(window);

    glfwSetInputMode(window, GLFW_STICKY_KEYS, GL_TRUE);
    glfwSetKeyCallback(window, key_callback);

    int version = gladLoadGL(glfwGetProcAddress);
    if (version == 0)
    {
        std::cerr << "Failed to initialize OpenGL context." << std::endl;
        return -1;
    }

    // 2. Global Render Settings
    glClearColor(0.2f, 0.2f, 0.25f, 0.0f);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);

    // 3. Load Shaders and Textures
    GLuint sharedProgramID = LoadShadersFromFile("../lab2/box.vert", "../lab2/box.frag");

    GLuint gridTextureID = LoadTextureTileBox("../lab2/grid.jpg");
    GLuint parkTextureID = LoadTextureTileBox("../lab2/park.jpg");
    GLuint concreteTextureID = LoadTextureTileBox("../lab2/concrete.jpg");
    GLuint barkTextureID = LoadTextureTileBox("../lab2/bark.jpg");
    GLuint leavesTextureID = LoadTextureTileBox("../lab2/leaves.jpg");
    GLuint tubeFacadeTextureID = LoadTextureTileBox("../lab2/tube_facade.jpg");
    GLuint tubeRoofTextureID = LoadTextureTileBox("../lab2/tube_roof.jpg");
    GLuint plazaTextureID = LoadTextureTileBox("../lab2/plaza.jpg");
    GLuint stoneTextureID = LoadTextureTileBox("../lab2/stone.jpg");
    GLuint waterTextureID = LoadTextureTileBox("../lab2/water.jpg");

    GLuint facadeTextureIDs[] = {
       LoadTextureTileBox("../lab2/facade0.jpg"),
       LoadTextureTileBox("../lab2/facade1.jpg"),
       LoadTextureTileBox("../lab2/facade3.jpg"),
       LoadTextureTileBox("../lab2/facade4.jpg")
    };

    GLuint roofTextureIDs[] = {
        LoadTextureTileBox("../lab2/roof0.jpg"),
        LoadTextureTileBox("../lab2/roof1.jpg"),
        LoadTextureTileBox("../lab2/roof2.jpg")
    };

    // Vector containers to store objects for batched rendering
    std::vector<Building> buildings;
    std::vector<TubeBuilding> tubeBuildings;
    std::vector<Tube> trunks;
    std::vector<Pyramid> canopies;

    // 4. Generate Procedural City Grid (9x9 block)
    for (int x = -4; x <= 4; ++x) {
        for (int z = -4; z <= 4; ++z) {

            glm::vec3 tilePos(x * 30.0f, 0.0f, z * 30.0f);
            float emptyChance = static_cast <float> (rand()) / static_cast <float> (RAND_MAX);

            // 30% chance to generate an open space (Plaza Fountain or Park)
            if (emptyChance < 0.3f) {
                float fountainChance = static_cast<float>(rand()) / static_cast<float>(RAND_MAX);

                // 50% chance within open spaces to generate a Fountain
                if (fountainChance < 0.50f) {
                    const glm::vec3 white(1.0f);

                    // Plaza ground tile
                    Building plaza;
                    plaza.initialize(glm::vec3(tilePos.x, -5.0f, tilePos.z), glm::vec3(15.0f, 5.0f, 15.0f), concreteTextureID, plazaTextureID, sharedProgramID, 3.0f, 1.0f);
                    buildings.push_back(plaza);

                    // Base
                    Building base;
                    base.initialize(glm::vec3(tilePos.x, 0.5f, tilePos.z), glm::vec3(3.0f, 0.5f, 3.0f), stoneTextureID, stoneTextureID, sharedProgramID, 2.0f, 1.0f);
                    buildings.push_back(base);

                    // Water
                    Building water;
                    water.initialize(glm::vec3(tilePos.x, 1.05f, tilePos.z), glm::vec3(2.5f, 0.05f, 2.5f), waterTextureID, waterTextureID, sharedProgramID, 2.0f, 2.0f);
                    buildings.push_back(water);

                    // Pedestal
                    Tube pedestal;
                    pedestal.initialize(glm::vec3(tilePos.x, 2.0f, tilePos.z), glm::vec3(0.4f, 1.0f, 0.4f), stoneTextureID, sharedProgramID, white);
                    trunks.push_back(pedestal);

                    // Bowl
                    Tube bowl;
                    bowl.initialize(glm::vec3(tilePos.x, 3.15f, tilePos.z), glm::vec3(1.25f, 0.15f, 1.25f), stoneTextureID, sharedProgramID, white);
                    trunks.push_back(bowl);

                    // Jet
                    Tube jet;
                    jet.initialize(glm::vec3(tilePos.x, 4.05f, tilePos.z), glm::vec3(0.125f, 0.75f, 0.125f), waterTextureID, sharedProgramID, white);
                    trunks.push_back(jet);

                    continue;
                }

                // If not a Fountain, generate a Park with a tree
                Building parkTile;
                parkTile.initialize(glm::vec3(tilePos.x, -5.0f, tilePos.z), glm::vec3(15.0f, 5.0f, 15.0f), concreteTextureID, parkTextureID, sharedProgramID, 3.0f, 1.0f);
                buildings.push_back(parkTile);

                Tube trunk;
                trunk.initialize(glm::vec3(tilePos.x, 2.0f, tilePos.z), glm::vec3(0.5f, 2.0f, 0.5f), barkTextureID, sharedProgramID);
                trunks.push_back(trunk);

                Pyramid canopy;
                canopy.initialize(glm::vec3(tilePos.x, 8.0f, tilePos.z), glm::vec3(3.0f, 4.0f, 3.0f), leavesTextureID, sharedProgramID);
                canopies.push_back(canopy);

                continue;
            }

            // Standard ground tile for a building
            Building groundTile;
            groundTile.initialize(glm::vec3(tilePos.x, -5.0f, tilePos.z), glm::vec3(15.0f, 5.0f, 15.0f), concreteTextureID, gridTextureID, sharedProgramID, 3.0f, 1.0f);
            buildings.push_back(groundTile);

            float buildingTypeChance = static_cast <float> (rand()) / static_cast <float> (RAND_MAX);
            float randomHeight = 25.0f + (rand() % 50);
            glm::vec3 pos(tilePos.x, randomHeight, tilePos.z);

            // 20% chance for a cylindrical skyscraper, 80% for a cubic building
            if (buildingTypeChance < 0.2f) {
                TubeBuilding tubeSkyscraper;
                tubeSkyscraper.initialize(pos, glm::vec3(10.0f, randomHeight, 10.0f), tubeFacadeTextureID, tubeRoofTextureID, sharedProgramID, 2.0f, 5.0f);
                tubeBuildings.push_back(tubeSkyscraper);
            } else {
                Building b;
                glm::vec3 scale(10.0f, randomHeight, 10.0f);
                int textureIndex = rand() % 4;
                int roofIndex = rand() % 3;
                b.initialize(pos, scale, facadeTextureIDs[textureIndex], roofTextureIDs[roofIndex], sharedProgramID, 1.0f, 5.0f);
                buildings.push_back(b);
            }
        }
    }

    Skybox skybox;
    skybox.initialize(glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3(500.0f, 500.0f, 500.0f), sharedProgramID);

    eye_center.y = viewDistance * cos(viewPolar);
    eye_center.x = viewDistance * cos(viewAzimuth);
    eye_center.z = viewDistance * sin(viewAzimuth);

    glm::mat4 viewMatrix, projectionMatrix;
    glm::float32 FoV = 45;
    glm::float32 zNear = 0.1f;
    glm::float32 zFar = 2000.0f;
    projectionMatrix = glm::perspective(glm::radians(FoV), 4.0f / 3.0f, zNear, zFar);

    // 5. Main Render Loop
    do
    {
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        viewMatrix = glm::lookAt(eye_center, lookat, up);
        glm::mat4 vp = projectionMatrix * viewMatrix;

        skybox.position = eye_center;
        skybox.render(vp);

        for (Building& b : buildings) { b.render(vp); }
        for (TubeBuilding& tb : tubeBuildings) { tb.render(vp); }
        for (Tube& t : trunks) { t.render(vp); }
        for (Pyramid& p : canopies) { p.render(vp); }

        glfwSwapBuffers(window);
        glfwPollEvents();

    }
    while (!glfwWindowShouldClose(window));

    // 6. Cleanup Memory and Buffers
    skybox.cleanup();
    for (Building& b : buildings) { b.cleanup(); }
    for (TubeBuilding& tb : tubeBuildings) { tb.cleanup(); }
    for (Tube& t : trunks) { t.cleanup(); }
    for (Pyramid& p : canopies) { p.cleanup(); }

    glDeleteProgram(sharedProgramID);
    glDeleteTextures(1, &gridTextureID);
    glDeleteTextures(1, &parkTextureID);
    glDeleteTextures(1, &concreteTextureID);
    glDeleteTextures(1, &barkTextureID);
    glDeleteTextures(1, &leavesTextureID);
    glDeleteTextures(1, &tubeFacadeTextureID);
    glDeleteTextures(1, &tubeRoofTextureID);
    glDeleteTextures(1, &plazaTextureID);
    glDeleteTextures(1, &stoneTextureID);
    glDeleteTextures(1, &waterTextureID);

    for(int i = 0; i < 4; i++) {
        glDeleteTextures(1, &facadeTextureIDs[i]);
    }
    for(int i = 0; i < 3; i++) {
        glDeleteTextures(1, &roofTextureIDs[i]);
    }

    glfwTerminate();

    return 0;
}

// ---------------
// INPUT CALLBACKS
// ---------------

void key_callback(GLFWwindow *window, int key, int scancode, int action, int mode)
{
    if (key == GLFW_KEY_R && action == GLFW_PRESS)
    {
        viewAzimuth = 0.f;
        viewPolar = 0.f;
        eye_center.y = viewDistance * cos(viewPolar);
        eye_center.x = viewDistance * cos(viewAzimuth);
        eye_center.z = viewDistance * sin(viewAzimuth);
        std::cout << "Reset." << std::endl;
    }

    if (key == GLFW_KEY_UP && (action == GLFW_REPEAT || action == GLFW_PRESS))
    {
        viewPolar -= 0.1f;
        eye_center.y = viewDistance * cos(viewPolar);
    }

    if (key == GLFW_KEY_DOWN && (action == GLFW_REPEAT || action == GLFW_PRESS))
    {
        viewPolar += 0.1f;
        eye_center.y = viewDistance * cos(viewPolar);
    }

    if (key == GLFW_KEY_LEFT && (action == GLFW_REPEAT || action == GLFW_PRESS))
    {
        viewAzimuth -= 0.1f;
        eye_center.x = viewDistance * cos(viewAzimuth);
        eye_center.z = viewDistance * sin(viewAzimuth);
    }

    if (key == GLFW_KEY_RIGHT && (action == GLFW_REPEAT || action == GLFW_PRESS))
    {
        viewAzimuth += 0.1f;
        eye_center.x = viewDistance * cos(viewAzimuth);
        eye_center.z = viewDistance * sin(viewAzimuth);
    }

    if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS)
        glfwSetWindowShouldClose(window, GL_TRUE);
}