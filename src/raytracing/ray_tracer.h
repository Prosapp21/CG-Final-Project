#pragma once

#include <glad/gl.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/random.hpp>

#include "animation/skinned_character.h"
#include "world/chunk_manager.h"

#include <vector>

struct Ray {
	glm::vec3 origin;
	glm::vec3 direction;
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
	std::vector<glm::ivec3> triangles;	// The three vertices of each triangle
	std::vector<Node> nodes;

	void build();
	int buildNode(int first, int count);
	void computeBox(Node &node);
	void updateBoxes();
	bool intersectBox(const Ray &ray, const Node &node, float maxDistance) const;
	bool intersectTriangle(const Ray &ray, const glm::ivec3 &triangle, float maxDistance) const;
	bool intersect(const Ray &ray, float maxDistance, int nodeIndex = 0) const;
};

struct RayTracer {
	int raysPerPixel = 4;
	float lightRadius = 0.08f;	// The light is a sphere, about as big as the glass of the lantern
	float lightRange = 30.0f;	// Further away the light is too weak to see its shadows
	std::vector<glm::vec3> lightPoints;

	BVH world;		// Trees and rocks
	BVH character;

	// The mesh of the character, the same data as in skinned_gbuffer.vert
	std::vector<glm::vec3> vertexPositions;
	std::vector<glm::u8vec4> vertexJoints;
	std::vector<glm::vec4> vertexWeights;

	// The positions and normals of the G-Buffer, and the ray traced image
	std::vector<glm::vec4> positions;
	std::vector<glm::vec4> normals;
	std::vector<glm::vec4> pixels;

	void initialize(const MyBot &bot);
	void addMesh(const GLfloat *vertexData, const GLuint *indexData, int numIndices, glm::mat4 modelMatrix);
	void updateWorld(const ChunkManager &chunkManager);
	void updateCharacter(const MyBot &bot);
	float traceShadow(glm::vec3 position, glm::vec3 normal, int pattern) const;
	void renderRows(int width, int height, int firstRow, int rowStep);
	void render(int width, int height);
};
