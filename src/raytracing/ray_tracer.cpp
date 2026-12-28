#include "raytracing/ray_tracer.h"

#include <algorithm>
#include <thread>

// The ray triangle intersection, the soft shadows and the reflections are from the ray tracing lecture

// The camera and the lights, defined in main.cpp
extern glm::vec3 eye_center;
extern glm::vec3 lightPosition;
extern glm::vec3 lightIntensity;
extern glm::vec3 moonDirection;
extern glm::vec3 moonIntensity;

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
bool BVH::intersectTriangle(const Ray &ray, const glm::ivec3 &triangle, Hit &hit) const {
	glm::vec3 A = vertices[triangle.x];
	glm::vec3 B = vertices[triangle.y];
	glm::vec3 C = vertices[triangle.z];
	glm::vec3 N = glm::cross(B - A, C - A);

	float NdotD = glm::dot(N, ray.direction);
	if (NdotD == 0.0f) return false;

	float t = glm::dot(N, A - ray.origin) / NdotD;
	if (t < 0.0f || t > hit.distance) return false;

	glm::vec3 P = ray.origin + t * ray.direction;
	float a = glm::dot(N, glm::cross(C - B, P - B));
	float b = glm::dot(N, glm::cross(A - C, P - C));
	float c = glm::dot(N, glm::cross(B - A, P - A));
	if (a < 0.0f || b < 0.0f || c < 0.0f) return false;

	hit.distance = t;
	hit.triangle = triangle;
	hit.barycentric = glm::vec3(a, b, c) / (a + b + c);
	return true;
}

bool BVH::intersect(const Ray &ray, float maxDistance, int nodeIndex) const {
	if (nodes.empty()) return false;

	const Node &node = nodes[nodeIndex];
	if (!intersectBox(ray, node, maxDistance)) return false;

	if (node.count > 0) {
		Hit hit;
		hit.distance = maxDistance;
		for (int i = node.first; i < node.first + node.count; ++i) {
			if (intersectTriangle(ray, triangles[i], hit)) return true;
		}
		return false;
	}
	return intersect(ray, maxDistance, node.left) || intersect(ray, maxDistance, node.right);
}

// Find the nearest triangle. Every hit makes hit.distance shorter, so the boxes behind it are skipped
bool BVH::intersectNearest(const Ray &ray, Hit &hit, int nodeIndex) const {
	if (nodes.empty()) return false;

	const Node &node = nodes[nodeIndex];
	if (!intersectBox(ray, node, hit.distance)) return false;

	bool found = false;
	if (node.count > 0) {
		for (int i = node.first; i < node.first + node.count; ++i) {
			if (intersectTriangle(ray, triangles[i], hit)) found = true;
		}
		return found;
	}
	if (intersectNearest(ray, hit, node.left)) found = true;
	if (intersectNearest(ray, hit, node.right)) found = true;
	return found;
}

// Ray tracer

// Find the data of an accessor, in the same way as prepareSkinning of Lab 4
static const unsigned char *getData(const tinygltf::Model &model, int accessorIndex) {
	const tinygltf::Accessor &accessor = model.accessors[accessorIndex];
	const tinygltf::BufferView &bufferView = model.bufferViews[accessor.bufferView];
	const tinygltf::Buffer &buffer = model.buffers[bufferView.buffer];
	return buffer.data.data() + accessor.byteOffset + bufferView.byteOffset;
}

void RayTracer::initialize(const MyBot &bot, const CustomModel &lamp, const ChunkManager &chunkManager) {
	// Random points inside the light, 16 different sets of them
	for (int i = 0; i < 16 * raysPerPixel; ++i) {
		lightPoints.push_back(glm::ballRand(lightRadius));
	}

	// Copy the mesh of the character
	const tinygltf::Mesh &mesh = bot.model.meshes[0];
	for (size_t i = 0; i < mesh.primitives.size(); ++i) {
		const tinygltf::Primitive &primitive = mesh.primitives[i];
		const std::vector<double> &color = bot.model.materials[primitive.material].pbrMetallicRoughness.baseColorFactor;
		addPrimitive(character, vertexPositions, bot.model, primitive, glm::vec3(color[0], color[1], color[2]));

		int numVertices = bot.model.accessors[primitive.attributes.at("POSITION")].count;
		const glm::u8vec4 *joint = (const glm::u8vec4 *)getData(bot.model, primitive.attributes.at("JOINTS_0"));
		const glm::vec4 *weight = (const glm::vec4 *)getData(bot.model, primitive.attributes.at("WEIGHTS_0"));
		vertexJoints.insert(vertexJoints.end(), joint, joint + numVertices);
		vertexWeights.insert(vertexWeights.end(), weight, weight + numVertices);
	}
	updateCharacter(bot);
	character.build();

	// Copy the mesh of the lantern without the glass, and with the colors of the flame from CustomModel::drawMesh
	for (size_t i = 0; i < lamp.model.meshes.size(); ++i) {
		const tinygltf::Primitive &primitive = lamp.model.meshes[i].primitives[0];
		const tinygltf::Material &material = lamp.model.materials[primitive.material];
		if (material.alphaMode.compare("BLEND") == 0) continue;

		const std::vector<double> &color = material.pbrMetallicRoughness.baseColorFactor;
		glm::vec3 lampColor(color[0], color[1], color[2]);
		if (material.name.compare("mat12") == 0) lampColor = glm::vec3(14.0f, 7.0f, 2.0f);
		if (material.name.compare("mat13") == 0) lampColor = glm::vec3(5.0f, 1.4f, 0.15f);
		addPrimitive(lantern, lanternPositions, lamp.model, primitive, lampColor);
	}
	updateLantern(lamp);
	lantern.build();

	// The sky is a box around the rays
	const Skybox &skybox = chunkManager.skybox;
	addMesh(sky, skybox.vertex_buffer_data, skybox.uv_buffer_data, skybox.index_buffer_data, 36, skybox.textureID, glm::vec3(1.0f), glm::mat4(1.0f));
	sky.build();

	// Level 3 has 128 x 128 pixels, that is enough for the reflections
	loadTexture(skybox.textureID, 0);
	loadTexture(chunkManager.barkTextureID, 3);
	loadTexture(chunkManager.leavesTextureID, 3);
	loadTexture(chunkManager.stoneTextureID, 3);
	loadTexture(chunkManager.snowTextureID, 3);
}

// Copy one level of the mipmaps of a texture from OpenGL
void RayTracer::loadTexture(GLuint textureID, int level) {
	Texture &texture = textures[textureID];
	glBindTexture(GL_TEXTURE_2D, textureID);
	glGetTexLevelParameteriv(GL_TEXTURE_2D, level, GL_TEXTURE_WIDTH, &texture.width);
	glGetTexLevelParameteriv(GL_TEXTURE_2D, level, GL_TEXTURE_HEIGHT, &texture.height);

	texture.pixels.resize(texture.width * texture.height);
	glPixelStorei(GL_PACK_ALIGNMENT, 1);
	glGetTexImage(GL_TEXTURE_2D, level, GL_RGB, GL_UNSIGNED_BYTE, texture.pixels.data());
}

// Add a part of a glTF model, with one color
void RayTracer::addPrimitive(BVH &bvh, std::vector<glm::vec3> &positions, const tinygltf::Model &model, const tinygltf::Primitive &primitive, glm::vec3 color) {
	int start = positions.size();

	const tinygltf::Accessor &accessor = model.accessors[primitive.attributes.at("POSITION")];
	int byteStride = accessor.ByteStride(model.bufferViews[accessor.bufferView]);
	const unsigned char *data = getData(model, primitive.attributes.at("POSITION"));
	for (size_t i = 0; i < accessor.count; ++i) {
		positions.push_back(*(const glm::vec3 *)(data + i * byteStride));
		bvh.colors.push_back(color);
	}
	bvh.vertices.resize(positions.size());

	int numIndices = model.accessors[primitive.indices].count;
	const unsigned short *index = (const unsigned short *)getData(model, primitive.indices);
	for (int i = 0; i < numIndices; i += 3) {
		bvh.triangles.push_back(glm::ivec3(start + index[i], start + index[i + 1], start + index[i + 2]));
	}
}

// Add a mesh of the chunk manager, with its texture
void RayTracer::addMesh(BVH &bvh, const GLfloat *vertexData, const GLfloat *uvData, const GLuint *indexData, int numIndices, GLuint textureID, glm::vec3 color, glm::mat4 modelMatrix) {
	for (int i = 0; i < numIndices; i += 3) {
		int start = bvh.vertices.size();
		for (int j = 0; j < 3; ++j) {
			const GLfloat *vertex = vertexData + 3 * indexData[i + j];
			const GLfloat *uv = uvData + 2 * indexData[i + j];
			bvh.vertices.push_back(glm::vec3(modelMatrix * glm::vec4(vertex[0], vertex[1], vertex[2], 1.0f)));
			bvh.uvs.push_back(glm::vec2(uv[0], uv[1]));
			bvh.colors.push_back(color);
			bvh.textureIDs.push_back(textureID);
		}
		bvh.triangles.push_back(glm::ivec3(start, start + 1, start + 2));
	}
}

void RayTracer::updateWorld(const ChunkManager &chunkManager) {
	const Building &box = chunkManager.sharedBox;
	const Tube &trunk = chunkManager.sharedTrunk;
	const Pyramid &canopy = chunkManager.sharedCanopy;

	world.vertices.clear();
	world.colors.clear();
	world.uvs.clear();
	world.textureIDs.clear();
	world.triangles.clear();

	for (auto &chunk : chunkManager.activeChunks) {
		for (const WorldObject &obj : chunk.second) {
			// The ground and ice tiles are below everything else, so they cannot cast a shadow or show in the ice
			if (obj.position.y < 0.0f) continue;

			glm::mat4 modelMatrix = glm::mat4(1.0f);
			modelMatrix = glm::translate(modelMatrix, obj.position);
			modelMatrix = glm::rotate(modelMatrix, glm::radians(obj.rotationY), glm::vec3(0.0f, 1.0f, 0.0f));
			modelMatrix = glm::scale(modelMatrix, obj.scale);

			if (obj.type == 0) {
				addMesh(world, box.vertex_buffer_data, box.uv_buffer_data, box.index_buffer_data, 24, obj.facadeTextureID, obj.baseColor, modelMatrix);
				addMesh(world, box.vertex_buffer_data, box.uv_buffer_data, box.index_buffer_data + 24, 6, obj.roofTextureID, obj.baseColor, modelMatrix);
			}
			if (obj.type == 1) addMesh(world, trunk.vertex_buffer_data.data(), trunk.uv_buffer_data.data(), trunk.index_buffer_data.data(), trunk.numIndices, obj.facadeTextureID, obj.baseColor, modelMatrix);
			if (obj.type == 2) addMesh(world, canopy.vertex_buffer_data, canopy.uv_buffer_data, canopy.index_buffer_data, 18, obj.facadeTextureID, obj.baseColor, modelMatrix);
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

void RayTracer::updateLantern(const CustomModel &lamp) {
	glm::mat4 modelMatrix = lamp.getModelMatrix();
	for (size_t i = 0; i < lanternPositions.size(); ++i) {
		lantern.vertices[i] = glm::vec3(modelMatrix * glm::vec4(lanternPositions[i], 1.0f));
	}
	lantern.updateBoxes();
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

// The color of the triangle that was hit. The barycentric coordinates interpolate the UVs, as OpenGL does
glm::vec3 RayTracer::getColor(const BVH &bvh, const Hit &hit) const {
	glm::vec3 color = bvh.colors[hit.triangle.x];
	if (bvh.uvs.empty()) return color;

	glm::vec2 uv = hit.barycentric.x * bvh.uvs[hit.triangle.x] + hit.barycentric.y * bvh.uvs[hit.triangle.y] + hit.barycentric.z * bvh.uvs[hit.triangle.z];
	const Texture &texture = textures.at(bvh.textureIDs[hit.triangle.x]);
	int x = (int)(glm::fract(uv.x) * texture.width) % texture.width;
	int y = (int)(glm::fract(uv.y) * texture.height) % texture.height;
	glm::vec3 texel = glm::vec3(texture.pixels[y * texture.width + x]) / 255.0f;
	return color * glm::pow(texel, glm::vec3(2.2f)); // From gamma to linear, OpenGL does this for GL_SRGB
}

// The light at the point that the ray hits, with a shadow ray to the moon and another one to the lantern
glm::vec3 RayTracer::shade(const Ray &ray, const BVH &bvh, const Hit &hit) const {
	glm::vec3 color = getColor(bvh, hit);
	if (color.r > 1.0f) return color; // The flame

	glm::vec3 A = bvh.vertices[hit.triangle.x];
	glm::vec3 B = bvh.vertices[hit.triangle.y];
	glm::vec3 C = bvh.vertices[hit.triangle.z];
	glm::vec3 N = glm::normalize(glm::cross(B - A, C - A));
	if (glm::dot(N, ray.direction) > 0.0f) N = -N;

	Ray shadowRay;
	shadowRay.origin = ray.origin + hit.distance * ray.direction + N * 0.01f;
	glm::vec3 light(0.04f, 0.06f, 0.11f); // Ambient light, the same as in composite.frag

	shadowRay.direction = moonDirection;
	float cosTheta = glm::dot(N, moonDirection);
	if (cosTheta > 0.0f && !world.intersect(shadowRay, 1000.0f) && !character.intersect(shadowRay, 1000.0f)) {
		light += moonIntensity * cosTheta;
	}

	glm::vec3 toLight = lightPosition - shadowRay.origin;
	float distance = glm::length(toLight);
	shadowRay.direction = toLight / distance;
	cosTheta = glm::dot(N, shadowRay.direction);
	if (cosTheta > 0.0f && !world.intersect(shadowRay, distance) && !character.intersect(shadowRay, distance)) {
		light += lightIntensity * cosTheta / (distance * distance);
	}
	return color * light;
}

// Shoot a ray in the direction of the mirror reflection. The result is the color of the nearest object
glm::vec3 RayTracer::traceReflection(glm::vec3 position, glm::vec3 normal) const {
	glm::vec3 I = glm::normalize(position - eye_center);
	Ray ray;
	ray.origin = position + normal * 0.01f;
	ray.direction = I - 2.0f * normal * glm::dot(I, normal);

	Hit hit;
	const BVH *object = NULL;
	if (world.intersectNearest(ray, hit)) object = &world;
	if (character.intersectNearest(ray, hit)) object = &character;
	if (lantern.intersectNearest(ray, hit)) object = &lantern;
	if (object != NULL) return shade(ray, *object, hit);

	// No intersection, so the ray ends in the sky. The formula is from skybox.frag
	ray.origin = glm::vec3(0.0f);
	if (!sky.intersectNearest(ray, hit)) return glm::vec3(0.0f);
	glm::vec3 color = getColor(sky, hit);
	return 8.0f * color * color;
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

			// Only the ice reflects
			glm::vec3 reflection(0.0f);
			if (normals[y * width + x].w > 0.0f) reflection = traceReflection(position, normal);

			pixels[y * width + x] = glm::vec4(reflection, shadow);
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
