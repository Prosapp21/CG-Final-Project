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
	GLuint mvpMatrixID;
	GLuint modelMatrixID;
	GLuint jointMatricesID;
	GLuint useTextureID;
	GLuint baseColorID;
	GLuint emissiveColorID;
	GLuint materialReflectivityID;
	GLuint textureSamplerID;
	GLuint programID;

	glm::vec3 position = glm::vec3(0.0f, 0.0f, 0.0f);
	glm::vec3 scale = glm::vec3(0.027f, 0.027f, 0.027f); // makes the character 1.7 m tall
	float rotationY = 0.0f;
	glm::vec3 baseColor = glm::vec3(0.75f, 0.78f, 0.85f);
	bool useTexture = false;
	GLuint textureID = 0;

	int handJointIndex = -1;
	bool showSkeleton = false;
	Skeleton skeleton;

	// The clip does not end on the pose it starts with, and the spine jumps at 34.2 seconds.
	// The poses at these two times (in seconds) match, so only the part between them is repeated.
	float loopStart = 21.27f;
	float loopEnd = 33.60f;
	float clipGroundHeight = 33.5f; // height of the ground in the clip, the standing pose has it at 0
	float clipLean = 5.9f; // degrees the character leans sideways in the clip, because it runs in a circle

	// Pose for standing still, with the right arm holding the lantern
	std::vector<glm::mat4> standingPose;
	// How much each joint follows the clip: 1 = fully, 0 = always stays in the standing pose
	std::vector<float> clipWeight;

	tinygltf::Model model;

	struct PrimitiveObject {
		GLuint vao;
		std::map<int, GLuint> vbos;
	};
	std::vector<PrimitiveObject> primitiveObjects;

	struct SkinObject {
		std::vector<glm::mat4> inverseBindMatrices;  

		std::vector<glm::mat4> globalJointTransforms;

		std::vector<glm::mat4> jointMatrices;
	};
	std::vector<SkinObject> skinObjects;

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
		std::vector<SamplerObject> samplers;
	};
	std::vector<AnimationObject> animationObjects;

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
	void updateAnimation(
		const tinygltf::Model &model, 
		const tinygltf::Animation &anim, 
		const AnimationObject &animationObject, 
		float time,
		std::vector<glm::mat4> &nodeTransforms);
	void updateSkinning(const std::vector<glm::mat4> &nodeTransforms);
	void turnJoint(const std::string &name, float degrees, glm::vec3 axis);
	void prepareStandingPose();
	void ignoreClip(int nodeIndex);
	void keepInPlace(glm::mat4 &hips);
	glm::mat4 blendTransforms(const glm::mat4 &from, const glm::mat4 &to, float amount);
	void update(float time, float walkAmount);
	bool loadModel(tinygltf::Model &model, const char *filename);
	void initialize(const char *filename, GLuint gBufferSkinnedProgramID, glm::vec3 startPos = glm::vec3(0.0f), glm::vec3 modelScale = glm::vec3(0.027f));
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
	glm::mat4 getHandWorldTransform() const;
	glm::vec3 getHandWorldPosition() const;
	void render(glm::mat4 cameraMatrix);
	void cleanup();
};