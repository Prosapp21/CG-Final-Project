#include "raytracing/ray_tracer.h"

#include <algorithm>
#include <thread>

// The ray triangle intersection and the soft shadows are from the ray tracing lecture

// The flame of the lantern, defined in main.cpp
extern glm::vec3 lightPosition;

// BVH

void BVH::build() {
	nodes.clear();
	if (triangles.size() > 0) buildNode(0, triangles.size());
}

int BVH::buildNode(int first, int count) {
	Node node;
	node.first = first;
	node.count = count;
	computeBox(node);

	int nodeIndex = nodes.size();
	nodes.push_back(node);

	if (count > 4) {
		// Split the longest side of the box, with half of the triangles on each side
		glm::vec3 size = node.boxMax - node.boxMin;
		int axis = 0;
		if (size.y > size[axis]) axis = 1;
		if (size.z > size[axis]) axis = 2;

		int half = count / 2;
		std::nth_element(triangles.begin() + first, triangles.begin() + first + half, triangles.begin() + first + count,
			[&](const glm::ivec3 &t0, const glm::ivec3 &t1) {
				float center0 = vertices[t0.x][axis] + vertices[t0.y][axis] + vertices[t0.z][axis];
				float center1 = vertices[t1.x][axis] + vertices[t1.y][axis] + vertices[t1.z][axis];
				return center0 < center1;
			});

		int left = buildNode(first, half);
		int right = buildNode(first + half, count - half);
		nodes[nodeIndex].left = left;
		nodes[nodeIndex].right = right;
		nodes[nodeIndex].count = 0;
	}
	return nodeIndex;
}

void BVH::computeBox(Node &node) {
	node.boxMin = glm::vec3(1e30f);
	node.boxMax = glm::vec3(-1e30f);
	for (int i = node.first; i < node.first + node.count; ++i) {
		for (int j = 0; j < 3; ++j) {
			glm::vec3 vertex = vertices[triangles[i][j]];
			node.boxMin = glm::min(node.boxMin, vertex);
			node.boxMax = glm::max(node.boxMax, vertex);
		}
	}
}

// When the triangles have moved, the tree stays the same and only the boxes change.
// The smaller boxes are later in the list than the box around them, so go backwards
void BVH::updateBoxes() {
	for (int i = (int)nodes.size() - 1; i >= 0; --i) {
		Node &node = nodes[i];
		if (node.count > 0) {
			computeBox(node);
		} else {
			node.boxMin = glm::min(nodes[node.left].boxMin, nodes[node.right].boxMin);
			node.boxMax = glm::max(nodes[node.left].boxMax, nodes[node.right].boxMax);
		}
	}
}

// The ray hits the box if it is between all three pairs of sides at the same time
bool BVH::intersectBox(const Ray &ray, const Node &node, float maxDistance) const {
	glm::vec3 t0 = (node.boxMin - ray.origin) / ray.direction;
	glm::vec3 t1 = (node.boxMax - ray.origin) / ray.direction;
	glm::vec3 tMin = glm::min(t0, t1);
	glm::vec3 tMax = glm::max(t0, t1);

	float tEnter = glm::max(glm::max(tMin.x, tMin.y), glm::max(tMin.z, 0.0f));
	float tLeave = glm::min(glm::min(tMax.x, tMax.y), glm::min(tMax.z, maxDistance));
	return tEnter <= tLeave;
}

// Ray plane intersection, and then the barycentric coordinates to test if the point is inside the triangle
bool BVH::intersectTriangle(const Ray &ray, const glm::ivec3 &triangle, float maxDistance) const {
	glm::vec3 A = vertices[triangle.x];
	glm::vec3 B = vertices[triangle.y];
	glm::vec3 C = vertices[triangle.z];
	glm::vec3 N = glm::cross(B - A, C - A);

	float NdotD = glm::dot(N, ray.direction);
	if (NdotD == 0.0f) return false;

	float t = glm::dot(N, A - ray.origin) / NdotD;
	if (t < 0.0f || t > maxDistance) return false;

	glm::vec3 P = ray.origin + t * ray.direction;
	float a = glm::dot(N, glm::cross(C - B, P - B));
	float b = glm::dot(N, glm::cross(A - C, P - C));
	float c = glm::dot(N, glm::cross(B - A, P - A));
	return a >= 0.0f && b >= 0.0f && c >= 0.0f;
}

bool BVH::intersect(const Ray &ray, float maxDistance, int nodeIndex) const {
	if (nodes.empty()) return false;

	const Node &node = nodes[nodeIndex];
	if (!intersectBox(ray, node, maxDistance)) return false;

	if (node.count > 0) {
		for (int i = node.first; i < node.first + node.count; ++i) {
			if (intersectTriangle(ray, triangles[i], maxDistance)) return true;
		}
		return false;
	}
	return intersect(ray, maxDistance, node.left) || intersect(ray, maxDistance, node.right);
}

// Ray tracer

// Find the data of an accessor, in the same way as prepareSkinning of Lab 4
static const unsigned char *getData(const tinygltf::Model &model, int accessorIndex) {
	const tinygltf::Accessor &accessor = model.accessors[accessorIndex];
	const tinygltf::BufferView &bufferView = model.bufferViews[accessor.bufferView];
	const tinygltf::Buffer &buffer = model.buffers[bufferView.buffer];
	return buffer.data.data() + accessor.byteOffset + bufferView.byteOffset;
}

void RayTracer::initialize(const MyBot &bot) {
	// Random points inside the light, 16 different sets of them
	for (int i = 0; i < 16 * raysPerPixel; ++i) {
		lightPoints.push_back(glm::ballRand(lightRadius));
	}

	// Copy the mesh of the character
	const tinygltf::Mesh &mesh = bot.model.meshes[0];
	for (size_t i = 0; i < mesh.primitives.size(); ++i) {
		const tinygltf::Primitive &primitive = mesh.primitives[i];
		int start = vertexPositions.size();

		int numVertices = bot.model.accessors[primitive.attributes.at("POSITION")].count;
		const glm::vec3 *position = (const glm::vec3 *)getData(bot.model, primitive.attributes.at("POSITION"));
		const glm::u8vec4 *joint = (const glm::u8vec4 *)getData(bot.model, primitive.attributes.at("JOINTS_0"));
		const glm::vec4 *weight = (const glm::vec4 *)getData(bot.model, primitive.attributes.at("WEIGHTS_0"));
		vertexPositions.insert(vertexPositions.end(), position, position + numVertices);
		vertexJoints.insert(vertexJoints.end(), joint, joint + numVertices);
		vertexWeights.insert(vertexWeights.end(), weight, weight + numVertices);

		int numIndices = bot.model.accessors[primitive.indices].count;
		const unsigned short *index = (const unsigned short *)getData(bot.model, primitive.indices);
		for (int j = 0; j < numIndices; j += 3) {
			character.triangles.push_back(glm::ivec3(start + index[j], start + index[j + 1], start + index[j + 2]));
		}
	}

	character.vertices.resize(vertexPositions.size());
	updateCharacter(bot);
	character.build();
}

void RayTracer::addMesh(const GLfloat *vertexData, const GLuint *indexData, int numIndices, glm::mat4 modelMatrix) {
	for (int i = 0; i < numIndices; i += 3) {
		int start = world.vertices.size();
		for (int j = 0; j < 3; ++j) {
			const GLfloat *vertex = vertexData + 3 * indexData[i + j];
			world.vertices.push_back(glm::vec3(modelMatrix * glm::vec4(vertex[0], vertex[1], vertex[2], 1.0f)));
		}
		world.triangles.push_back(glm::ivec3(start, start + 1, start + 2));
	}
}

void RayTracer::updateWorld(const ChunkManager &chunkManager) {
	const Building &box = chunkManager.sharedBox;
	const Tube &trunk = chunkManager.sharedTrunk;
	const Pyramid &canopy = chunkManager.sharedCanopy;

	world.vertices.clear();
	world.triangles.clear();

	for (auto &chunk : chunkManager.activeChunks) {
		for (const WorldObject &obj : chunk.second) {
			// The ground and ice tiles are below everything else, so they cannot cast a shadow
			if (obj.position.y < 0.0f) continue;

			glm::mat4 modelMatrix = glm::mat4(1.0f);
			modelMatrix = glm::translate(modelMatrix, obj.position);
			modelMatrix = glm::rotate(modelMatrix, glm::radians(obj.rotationY), glm::vec3(0.0f, 1.0f, 0.0f));
			modelMatrix = glm::scale(modelMatrix, obj.scale);

			if (obj.type == 0) addMesh(box.vertex_buffer_data, box.index_buffer_data, 36, modelMatrix);
			if (obj.type == 1) addMesh(trunk.vertex_buffer_data.data(), trunk.index_buffer_data.data(), trunk.numIndices, modelMatrix);
			if (obj.type == 2) addMesh(canopy.vertex_buffer_data, canopy.index_buffer_data, 18, modelMatrix);
		}
	}
	world.build();
}

// Linear blend skinning on the CPU, the same as in skinned_gbuffer.vert
void RayTracer::updateCharacter(const MyBot &bot) {
	const std::vector<glm::mat4> &jointMatrices = bot.skinObjects[0].jointMatrices;
	glm::mat4 modelMatrix = bot.getModelMatrix();

	for (size_t i = 0; i < vertexPositions.size(); ++i) {
		glm::mat4 skinMatrix =
			vertexWeights[i].x * jointMatrices[vertexJoints[i].x] +
			vertexWeights[i].y * jointMatrices[vertexJoints[i].y] +
			vertexWeights[i].z * jointMatrices[vertexJoints[i].z] +
			vertexWeights[i].w * jointMatrices[vertexJoints[i].w];
		character.vertices[i] = glm::vec3(modelMatrix * (skinMatrix * glm::vec4(vertexPositions[i], 1.0f)));
	}
	character.updateBoxes();
}

// Shoot several rays to different points of the light. The result is the fraction of the rays that arrive
float RayTracer::traceShadow(glm::vec3 position, glm::vec3 normal, int pattern) const {
	Ray ray;
	ray.origin = position + normal * 0.01f;	// A bit above the surface, so that the ray does not hit it

	float visible = 0.0f;
	for (int i = 0; i < raysPerPixel; ++i) {
		glm::vec3 toLight = lightPosition + lightPoints[16 * i + pattern] - ray.origin;
		float distance = glm::length(toLight);
		ray.direction = toLight / distance;

		if (!character.intersect(ray, distance) && !world.intersect(ray, distance)) visible += 1.0f;
	}
	return visible / raysPerPixel;
}

void RayTracer::renderRows(int width, int height, int firstRow, int rowStep) {
	for (int y = firstRow; y < height; y += rowStep) {
		for (int x = 0; x < width; ++x) {
			glm::vec3 position = glm::vec3(positions[y * width + x]);
			glm::vec3 normal = glm::vec3(normals[y * width + x]);
			glm::vec3 toLight = lightPosition - position;

			// Only for the pixels that get light from the lantern. The sky has no normal
			float shadow = 1.0f;
			if (glm::dot(normal, toLight) > 0.0f && glm::length(toLight) < lightRange) {
				// The 16 pixels in every 4x4 square use different points of the light
				int pattern = (y % 4) * 4 + x % 4;
				shadow = traceShadow(position, normal, pattern);
			}
			pixels[y * width + x] = glm::vec4(0.0f, 0.0f, 0.0f, shadow);
		}
	}
}

void RayTracer::render(int width, int height) {
	pixels.resize(width * height);

	// Every thread renders some of the rows
	int numThreads = glm::max((int)std::thread::hardware_concurrency(), 1);
	std::vector<std::thread> threads;
	for (int i = 0; i < numThreads; ++i) {
		threads.push_back(std::thread(&RayTracer::renderRows, this, width, height, i, numThreads));
	}
	for (int i = 0; i < numThreads; ++i) threads[i].join();
}
