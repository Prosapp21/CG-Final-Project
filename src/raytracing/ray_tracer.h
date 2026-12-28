#pragma once

#include <glad/gl.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/random.hpp>

#include "animation/skinned_character.h"
#include "world/chunk_manager.h"
#include "world/custom_model.h"

#include <map>
#include <vector>

struct Ray {
	glm::vec3 origin;
	glm::vec3 direction;
};

// The triangle that a ray hits, and where
struct Hit {
	float distance = 1000.0f;
	glm::ivec3 triangle;
	glm::vec3 barycentric;
};

// A copy of an OpenGL texture for the ray tracer
struct Texture {
	int width, height;
	std::vector<glm::u8vec3> pixels;
};

// Bounding Volume Hierarchy: a tree of boxes with the triangles inside.
// A ray that misses a box misses everything in it, so only a few triangles have to be tested
struct BVH {
	struct Node {
		glm::vec3 boxMin, boxMax;
		int left, right;	// The two smaller boxes inside this one
		int first, count;	// The triangles inside this one, count is 0 if it has smaller boxes
	};

	std::vector<glm::vec3> vertices;
	std::vector<glm::vec3> colors;
	std::vector<glm::vec2> uvs;			// The character and the lantern have no texture, only colors
	std::vector<GLuint> textureIDs;
	std::vector<glm::ivec3> triangles;	// The three vertices of each triangle
	std::vector<Node> nodes;

	void build();
	int buildNode(int first, int count);
	void computeBox(Node &node);
	void updateBoxes();
	bool intersectBox(const Ray &ray, const Node &node, float maxDistance) const;
	bool intersectTriangle(const Ray &ray, const glm::ivec3 &triangle, Hit &hit) const;
	bool intersect(const Ray &ray, float maxDistance, int nodeIndex = 0) const;
	bool intersectNearest(const Ray &ray, Hit &hit, int nodeIndex = 0) const;
};

struct RayTracer {
	int raysPerPixel = 4;
	float lightRadius = 0.08f;	// The light is a sphere, about as big as the glass of the lantern
	float lightRange = 30.0f;	// Further away the light is too weak to see its shadows
	std::vector<glm::vec3> lightPoints;

	BVH world;		// Trees and rocks
	BVH character;
	BVH lantern;
	BVH sky;
	std::map<GLuint, Texture> textures;

	// The mesh of the character, the same data as in skinned_gbuffer.vert
	std::vector<glm::vec3> vertexPositions;
	std::vector<glm::u8vec4> vertexJoints;
	std::vector<glm::vec4> vertexWeights;
	std::vector<glm::vec3> lanternPositions;

	// The positions and normals of the G-Buffer, and the ray traced image
	std::vector<glm::vec4> positions;
	std::vector<glm::vec4> normals;
	std::vector<glm::vec4> pixels;

	void initialize(const MyBot &bot, const CustomModel &lamp, const ChunkManager &chunkManager);
	void loadTexture(GLuint textureID, int level);
	void addPrimitive(BVH &bvh, std::vector<glm::vec3> &positions, const tinygltf::Model &model, const tinygltf::Primitive &primitive, glm::vec3 color);
	void addMesh(BVH &bvh, const GLfloat *vertexData, const GLfloat *uvData, const GLuint *indexData, int numIndices, GLuint textureID, glm::vec3 color, glm::mat4 modelMatrix);
	void updateWorld(const ChunkManager &chunkManager);
	void updateCharacter(const MyBot &bot);
	void updateLantern(const CustomModel &lamp);
	float traceShadow(glm::vec3 position, glm::vec3 normal, int pattern) const;
	glm::vec3 getColor(const BVH &bvh, const Hit &hit) const;
	glm::vec3 shade(const Ray &ray, const BVH &bvh, const Hit &hit) const;
	glm::vec3 traceReflection(glm::vec3 position, glm::vec3 normal) const;
	void renderRows(int width, int height, int firstRow, int rowStep);
	void render(int width, int height);
};
