#pragma once

#include <glad/gl.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include <vector>
#include <map>
#include <utility>
#include <string>

struct BoxMesh {
    GLuint vertexArrayID = 0;
    GLuint vertexBufferID = 0;
    GLuint uvBufferID = 0;
    GLuint normalBufferID = 0;
    GLuint indexBufferID = 0;

    void initialize();
    void render(
        GLuint programID,
        const glm::mat4& vpMatrix,
        const glm::vec3& position,
        const glm::vec3& scale,
        float rotationYDeg,
        GLuint textureID,
        bool useTexture,
        const glm::vec3& baseColor,
        float reflectivity
    ) const;
    void cleanup();
};

struct CylinderMesh {
    GLuint vertexArrayID = 0;
    GLuint vertexBufferID = 0;
    GLuint uvBufferID = 0;
    GLuint normalBufferID = 0;
    GLuint indexBufferID = 0;
    int numIndices = 0;

    void initialize(int segments = 10);
    void render(
        GLuint programID,
        const glm::mat4& vpMatrix,
        const glm::vec3& position,
        const glm::vec3& scale,
        float rotationYDeg,
        GLuint textureID,
        bool useTexture,
        const glm::vec3& baseColor,
        float reflectivity
    ) const;
    void cleanup();
};

struct PyramidMesh {
    GLuint vertexArrayID = 0;
    GLuint vertexBufferID = 0;
    GLuint uvBufferID = 0;
    GLuint normalBufferID = 0;
    GLuint indexBufferID = 0;

    void initialize();
    void render(
        GLuint programID,
        const glm::mat4& vpMatrix,
        const glm::vec3& position,
        const glm::vec3& scale,
        float rotationYDeg,
        GLuint textureID,
        bool useTexture,
        const glm::vec3& baseColor,
        float reflectivity
    ) const;
    void cleanup();
};

struct SkyboxMesh {
    GLuint vertexArrayID = 0;
    GLuint vertexBufferID = 0;
    GLuint uvBufferID = 0;
    GLuint normalBufferID = 0;
    GLuint indexBufferID = 0;
    GLuint textureID = 0;

    void initialize(const char* skyTexturePath);
    void render(GLuint programID, const glm::mat4& vpMatrix, const glm::vec3& cameraPos, float scaleSize = 600.0f) const;
    void cleanup();
};

enum ObjectShape {
    SHAPE_BOX = 0,
    SHAPE_CYLINDER = 1,
    SHAPE_PYRAMID = 2
};

struct WorldObject {
    ObjectShape shape;
    glm::vec3 position;
    glm::vec3 scale;
    float rotationY;
    GLuint textureID;
    bool useTexture;
    glm::vec3 baseColor;
    float reflectivity; 
};

struct WorldChunk {
    int chunkX = 0;
    int chunkZ = 0;
    std::vector<WorldObject> objects;
};

class ChunkManager {
public:
    float chunkSize = 30.0f; 
    int viewRadius = 3;

    BoxMesh boxMesh;
    CylinderMesh cylinderMesh;
    PyramidMesh pyramidMesh;
    SkyboxMesh skyboxMesh;

    GLuint snowTextureID = 0;
    GLuint iceTextureID = 0;
    GLuint barkTextureID = 0;
    GLuint pineTextureID = 0;
    GLuint rockTextureID = 0;

    std::map<std::pair<int, int>, WorldChunk> activeChunks;

    void initialize();
    void update(const glm::vec3& focusPosition);
    void render(GLuint gBufferProgramID, const glm::mat4& vpMatrix, const glm::vec3& cameraPos) const;
    void renderSkybox(GLuint gBufferProgramID, const glm::mat4& vpMatrix, const glm::vec3& cameraPos) const;
    float getLakeCenterX(float worldZ) const;
    void cleanup();

private:
    WorldChunk generateChunk(int cx, int cz) const;
    static GLuint loadTextureTile(const char* filepath, unsigned char r, unsigned char g, unsigned char b);
    static unsigned int hash2D(int x, int z, unsigned int seed);
    static float hashFloat(int x, int z, unsigned int seed);
};