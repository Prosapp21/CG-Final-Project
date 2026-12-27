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

struct Skeleton {
	
	const std::string vertexShader = R"(
	#version 330 core

	layout(location = 0) in vec3 vertexPosition;

	uniform mat4 MVP;

	void main() {
		gl_Position =  MVP * vec4(vertexPosition, 1);
	}
	)";

	const std::string fragmentShader = R"(
	#version 330 core

	out vec3 finalColor;

	void main()
	{
		finalColor = vec3(0.2, 0.8, 0);
	}
	)";

	GLuint programID;
    GLuint mvpMatrixID;
	GLuint sphereVAO, sphereVBO, sphereEBO;
	int sphereIndexCount = 0;

	void initialize();
	void createSphereMesh(float radius, int sectorCount, int stackCount);
	void renderSphere(const glm::vec3& position, float radius, const glm::mat4& viewProjMatrix);
	void renderLine(const glm::vec3& start, const glm::vec3& end, const glm::mat4& viewProjMatrix);
	void renderSkeleton(const tinygltf::Model& model, 
        const tinygltf::Skin &skin, 
        const std::vector<glm::mat4> &globalTransforms,
        const glm::mat4& viewProjMatrix);
	void cleanup();
};

struct MyBot {
	// Shader variable IDs
	GLuint mvpMatrixID;
	GLuint modelMatrixID;
	GLuint jointMatricesID;
	GLuint lightPositionID;
	GLuint lightIntensityID;
	GLuint cameraPosID;
	GLuint useTextureID;
	GLuint baseColorID;
	GLuint emissiveColorID;
	GLuint materialReflectivityID;
	GLuint programID;

	// Place of the character in the world
	glm::vec3 position = glm::vec3(0.0f, 0.0f, 0.0f);
	glm::vec3 scale = glm::vec3(0.027f, 0.027f, 0.027f);	// 1.7 m tall
	float rotationY = 0.0f;

	// Joint that holds the lantern
	int handJointIndex = -1;

	bool showSkeleton = false;
	Skeleton skeleton;

	tinygltf::Model model;

	// Each VAO corresponds to each mesh primitive in the GLTF model
	struct PrimitiveObject {
		GLuint vao;
		std::map<int, GLuint> vbos;
	};
	std::vector<PrimitiveObject> primitiveObjects;

	// Skinning 
	struct SkinObject {
		// Transforms the geometry into the space of the respective joint
		std::vector<glm::mat4> inverseBindMatrices;  

		// Transforms the geometry following the movement of the joints
		std::vector<glm::mat4> globalJointTransforms;

		// Combined transforms
		std::vector<glm::mat4> jointMatrices;
	};
	std::vector<SkinObject> skinObjects;

	// Animation 
	struct SamplerObject {
		std::vector<float> input;
		std::vector<glm::vec4> output;
		int interpolation;
	};
	struct ChannelObject {
		int sampler;
		std::string targetPath;
		int targetNode;
	}; 
	struct AnimationObject {
		std::vector<SamplerObject> samplers;	// Animation data
	};
	std::vector<AnimationObject> animationObjects;

	// Pose for standing still, one transform for each node
	std::vector<glm::mat4> standingTransforms;
	float walkAmount = 0.0f;	// 0 = standing, 1 = walking

	glm::mat4 getNodeTransform(const tinygltf::Node& node);
	void computeLocalNodeTransform(const tinygltf::Model& model, 
		int nodeIndex, 
		std::vector<glm::mat4> &localTransforms);
	void computeGlobalNodeTransform(const tinygltf::Model& model, 
		const std::vector<glm::mat4> &localTransforms,
		int nodeIndex, const glm::mat4& parentTransform, 
		std::vector<glm::mat4> &globalTransforms);
	std::vector<SkinObject> prepareSkinning(const tinygltf::Model &model);
	int findKeyframeIndex(const std::vector<float>& times, float animationTime);
	std::vector<AnimationObject> prepareAnimation(const tinygltf::Model &model);
	void prepareStandingPose();
	void updateAnimation(
		const tinygltf::Model &model, 
		const tinygltf::Animation &anim, 
		const AnimationObject &animationObject, 
		float time,
		std::vector<glm::mat4> &nodeTransforms);
	void updateBlending(std::vector<glm::mat4> &nodeTransforms);
	void updateSkinning(const std::vector<glm::mat4> &nodeTransforms);
	void update(float time);
	bool loadModel(tinygltf::Model &model, const char *filename);
	void initialize();
	void bindMesh(std::vector<PrimitiveObject> &primitiveObjects,
				tinygltf::Model &model, tinygltf::Mesh &mesh);
	void bindModelNodes(std::vector<PrimitiveObject> &primitiveObjects, 
						tinygltf::Model &model,
						tinygltf::Node &node);
	std::vector<PrimitiveObject> bindModel(tinygltf::Model &model);
	void drawMesh(const std::vector<PrimitiveObject> &primitiveObjects,
				tinygltf::Model &model, tinygltf::Mesh &mesh);
	void drawModelNodes(const std::vector<PrimitiveObject>& primitiveObjects,
						tinygltf::Model &model, tinygltf::Node &node);
	void drawModel(const std::vector<PrimitiveObject>& primitiveObjects,
				tinygltf::Model &model);
	glm::mat4 getModelMatrix() const;
	glm::vec3 getHandWorldPosition() const;
	void render(glm::mat4 cameraMatrix);
	void cleanup();
};
