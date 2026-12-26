#include "animation/skinned_character.h"

#include <iomanip>
#define _USE_MATH_DEFINES
#include <math.h>

// ============================================================================
// Skeleton (Copied from lab4_skeleton.cpp)
// ============================================================================

	void Skeleton::initialize() {
		createSphereMesh(1.0f, 8, 8);

        programID = LoadShadersFromString(vertexShader, fragmentShader);
		if (programID == 0)
		{
			std::cerr << "Failed to load shaders." << std::endl;
		}

		mvpMatrixID = glGetUniformLocation(programID, "MVP");
	}

	void Skeleton::createSphereMesh(float radius, int sectorCount, int stackCount) {
		std::vector<GLfloat> vertices;
		std::vector<GLuint> indices;
		
		float x, y, z, xy;                            // vertex position
		float sectorStep = 2 * M_PI / sectorCount;
		float stackStep = M_PI / stackCount;
		float sectorAngle, stackAngle;

		for (int i = 0; i <= stackCount; ++i) {
			stackAngle = M_PI / 2 - i * stackStep;    // from pi/2 to -pi/2
			xy = radius * cosf(stackAngle);           // r * cos(u)
			z = radius * sinf(stackAngle);            // r * sin(u)

			for (int j = 0; j <= sectorCount; ++j) {
				sectorAngle = j * sectorStep;         // from 0 to 2pi
				x = xy * cosf(sectorAngle);           // x = r * cos(u) * cos(v)
				y = xy * sinf(sectorAngle);           // y = r * cos(u) * sin(v)

				vertices.push_back(x);
				vertices.push_back(y);
				vertices.push_back(z);
			}
		}

		for (int i = 0; i < stackCount; ++i) {
			int k1 = i * (sectorCount + 1);
			int k2 = k1 + sectorCount + 1;

			for (int j = 0; j < sectorCount; ++j, ++k1, ++k2) {
				if (i != 0) {
					indices.push_back(k1);
					indices.push_back(k2);
					indices.push_back(k1 + 1);
				}

				if (i != (stackCount - 1)) {
					indices.push_back(k1 + 1);
					indices.push_back(k2);
					indices.push_back(k2 + 1);
				}
			}
		}

		sphereIndexCount = indices.size();

		glGenVertexArrays(1, &sphereVAO);
		glGenBuffers(1, &sphereVBO);
		glGenBuffers(1, &sphereEBO);

		glBindVertexArray(sphereVAO);

		glBindBuffer(GL_ARRAY_BUFFER, sphereVBO);
		glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(GLfloat), vertices.data(), GL_STATIC_DRAW);

		glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, sphereEBO);
		glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(GLuint), indices.data(), GL_STATIC_DRAW);

		glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(GLfloat), (GLvoid*)0);
		glEnableVertexAttribArray(0);

		glBindVertexArray(0);
	}

	void Skeleton::renderSphere(const glm::vec3& position, float radius, const glm::mat4& viewProjMatrix) {
		glm::mat4 modelMatrix = glm::mat4(1.0f); 
        modelMatrix = glm::translate(modelMatrix, position);
        modelMatrix = glm::scale(modelMatrix, glm::vec3(radius));

        glm::mat4 mvp = viewProjMatrix * modelMatrix;

		glUseProgram(programID);
		glUniformMatrix4fv(mvpMatrixID, 1, GL_FALSE, &mvp[0][0]);

		glBindVertexArray(sphereVAO);
		glDrawElements(GL_TRIANGLES, sphereIndexCount, GL_UNSIGNED_INT, 0);
		glBindVertexArray(0);
	}

	void Skeleton::renderLine(const glm::vec3& start, const glm::vec3& end, const glm::mat4& viewProjMatrix) {
		glUniformMatrix4fv(mvpMatrixID, 1, GL_FALSE, &viewProjMatrix[0][0]);

		GLfloat vertices[] = { start.x, start.y, start.z, end.x, end.y, end.z };
		GLuint VBO, VAO;
		glGenVertexArrays(1, &VAO);
		glGenBuffers(1, &VBO);

		glBindVertexArray(VAO);
		glBindBuffer(GL_ARRAY_BUFFER, VBO);
		glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

		glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(GLfloat), (GLvoid*)0);
		glEnableVertexAttribArray(0);

		glUseProgram(programID);
		glBindVertexArray(VAO);
		glDrawArrays(GL_LINES, 0, 2);

		glBindVertexArray(0);
		glDeleteBuffers(1, &VBO);
		glDeleteVertexArrays(1, &VAO);
	}

	void Skeleton::renderSkeleton(const tinygltf::Model& model, 
        const tinygltf::Skin &skin, 
        const std::vector<glm::mat4> &globalTransforms,
        const glm::mat4& viewProjMatrix) 
    {
        if (skin.joints.size() <= 0) return;

		for (size_t j = 0; j < skin.joints.size(); ++j) {
            int nodeIndex = skin.joints[j];
            const tinygltf::Node &node = model.nodes[nodeIndex];
			if (node.translation.size() >= 0) {
                glm::vec3 jointPosition = 
                    glm::vec3(globalTransforms[nodeIndex][3]);
				renderSphere(jointPosition, 2.0f, viewProjMatrix);

				for (const int childIndex : node.children) {
					const auto& childNode = model.nodes[childIndex];
					(void)childNode;
					glm::vec3 childPosition = 
                        glm::vec3(globalTransforms[childIndex][3]);
					renderLine(jointPosition, childPosition, viewProjMatrix);
				}
			}
		}
	}

	void Skeleton::cleanup() {
		glDeleteBuffers(1, &sphereVBO);
		glDeleteBuffers(1, &sphereEBO);
		glDeleteVertexArrays(1, &sphereVAO);
		glDeleteProgram(programID);
	}

// ============================================================================
// MyBot (Adapted from lab4_character.cpp for skinned_gbuffer.vert & gbuffer.frag)
// ============================================================================

	glm::mat4 MyBot::getNodeTransform(const tinygltf::Node& node) {
		glm::mat4 transform(1.0f); 

		if (node.matrix.size() == 16) {
			transform = glm::make_mat4(node.matrix.data());
		} else {
			if (node.translation.size() == 3) {
				transform = glm::translate(transform, glm::vec3(node.translation[0], node.translation[1], node.translation[2]));
			}
			if (node.rotation.size() == 4) {
				glm::quat q(node.rotation[3], node.rotation[0], node.rotation[1], node.rotation[2]);
				transform *= glm::mat4_cast(q);
			}
			if (node.scale.size() == 3) {
				transform = glm::scale(transform, glm::vec3(node.scale[0], node.scale[1], node.scale[2]));
			}
		}
		return transform;
	}

	void MyBot::computeLocalNodeTransform(const tinygltf::Model& model, 
		int nodeIndex, 
		std::vector<glm::mat4> &localTransforms)
	{
		// ---------------------------------------
		// TODO: your code here
		// ---------------------------------------
		const tinygltf::Node& node = model.nodes[nodeIndex];
		localTransforms[nodeIndex] = getNodeTransform(node);

		for (int childIndex : node.children) {
			computeLocalNodeTransform(model, childIndex, localTransforms);
		}
	}

	void MyBot::computeGlobalNodeTransform(const tinygltf::Model& model, 
		const std::vector<glm::mat4> &localTransforms,
		int nodeIndex, const glm::mat4& parentTransform, 
		std::vector<glm::mat4> &globalTransforms)
	{
		// ----------------------------------------
		// TODO: your code here
		// ----------------------------------------
		const tinygltf::Node& node = model.nodes[nodeIndex];
		globalTransforms[nodeIndex] = parentTransform * localTransforms[nodeIndex];

		for (int childIndex : node.children) {
			computeGlobalNodeTransform(model, localTransforms, childIndex, globalTransforms[nodeIndex], globalTransforms);
		}
	}

	std::vector<MyBot::SkinObject> MyBot::prepareSkinning(const tinygltf::Model &model) {
		std::vector<SkinObject> skinObjects;

		// In our Blender exporter, the default number of joints that may influence a vertex is set to 4, just for convenient implementation in shaders.

		for (size_t i = 0; i < model.skins.size(); i++) {
			SkinObject skinObject;

			const tinygltf::Skin &skin = model.skins[i];

			// Read inverseBindMatrices
			const tinygltf::Accessor &accessor = model.accessors[skin.inverseBindMatrices];
			assert(accessor.type == TINYGLTF_TYPE_MAT4);
			const tinygltf::BufferView &bufferView = model.bufferViews[accessor.bufferView];
			const tinygltf::Buffer &buffer = model.buffers[bufferView.buffer];
			const float *ptr = reinterpret_cast<const float *>(
            	buffer.data.data() + accessor.byteOffset + bufferView.byteOffset);
			
			skinObject.inverseBindMatrices.resize(accessor.count);
			for (size_t j = 0; j < accessor.count; j++) {
				float m[16];
				memcpy(m, ptr + j * 16, 16 * sizeof(float));
				skinObject.inverseBindMatrices[j] = glm::make_mat4(m);
			}

			assert(skin.joints.size() == accessor.count);

			skinObject.globalJointTransforms.resize(skin.joints.size());
			skinObject.jointMatrices.resize(skin.joints.size());

			// ----------------------------------------------
			// TODO: your code here to compute joint matrices
			// ----------------------------------------------

			int rootNodeIndex = skin.joints[0];
			std::vector<glm::mat4> localNodeTransforms(model.nodes.size(), glm::mat4(1.0f));
			computeLocalNodeTransform(model, rootNodeIndex, localNodeTransforms);

			glm::mat4 parentTransform(1.0f);
			std::vector<glm::mat4> globalNodeTransforms(model.nodes.size(), glm::mat4(1.0f));
			computeGlobalNodeTransform(model, localNodeTransforms, rootNodeIndex, parentTransform, globalNodeTransforms);

			for (size_t j = 0; j < skin.joints.size(); j++) {
				int nodeIndex = skin.joints[j];
				skinObject.globalJointTransforms[j] = globalNodeTransforms[nodeIndex];
				skinObject.jointMatrices[j] = skinObject.globalJointTransforms[j] * skinObject.inverseBindMatrices[j];
			}

			// ----------------------------------------------

			skinObjects.push_back(skinObject);
		}
		return skinObjects;
	}

	int MyBot::findKeyframeIndex(const std::vector<float>& times, float animationTime) 
	{
		int left = 0;
		int right = times.size() - 1;

		while (left <= right) {
			int mid = (left + right) / 2;

			if (mid + 1 < times.size() && times[mid] <= animationTime && animationTime < times[mid + 1]) {
				return mid;
			}
			else if (times[mid] > animationTime) {
				right = mid - 1;
			}
			else { // animationTime >= times[mid + 1]
				left = mid + 1;
			}
		}

		// Target not found
		return times.size() - 2;
	}

	std::vector<MyBot::AnimationObject> MyBot::prepareAnimation(const tinygltf::Model &model) 
	{
		std::vector<AnimationObject> animationObjects;
		for (const auto &anim : model.animations) {
			AnimationObject animationObject;
			
			for (const auto &sampler : anim.samplers) {
				SamplerObject samplerObject;

				const tinygltf::Accessor &inputAccessor = model.accessors[sampler.input];
				const tinygltf::BufferView &inputBufferView = model.bufferViews[inputAccessor.bufferView];
				const tinygltf::Buffer &inputBuffer = model.buffers[inputBufferView.buffer];

				assert(inputAccessor.componentType == TINYGLTF_COMPONENT_TYPE_FLOAT);
				assert(inputAccessor.type == TINYGLTF_TYPE_SCALAR);

				// Input (time) values
				samplerObject.input.resize(inputAccessor.count);

				const unsigned char *inputPtr = &inputBuffer.data[inputBufferView.byteOffset + inputAccessor.byteOffset];
				const float *inputBuf = reinterpret_cast<const float*>(inputPtr);
				(void)inputBuf;

				// Read input (time) values
				int stride = inputAccessor.ByteStride(inputBufferView);
				for (size_t i = 0; i < inputAccessor.count; ++i) {
					samplerObject.input[i] = *reinterpret_cast<const float*>(inputPtr + i * stride);
				}
				
				const tinygltf::Accessor &outputAccessor = model.accessors[sampler.output];
				const tinygltf::BufferView &outputBufferView = model.bufferViews[outputAccessor.bufferView];
				const tinygltf::Buffer &outputBuffer = model.buffers[outputBufferView.buffer];

				assert(outputAccessor.componentType == TINYGLTF_COMPONENT_TYPE_FLOAT);

				const unsigned char *outputPtr = &outputBuffer.data[outputBufferView.byteOffset + outputAccessor.byteOffset];
				const float *outputBuf = reinterpret_cast<const float*>(outputPtr);
				(void)outputBuf;

				int outputStride = outputAccessor.ByteStride(outputBufferView);
				(void)outputStride;
				
				// Output values
				samplerObject.output.resize(outputAccessor.count);
				
				for (size_t i = 0; i < outputAccessor.count; ++i) {

					if (outputAccessor.type == TINYGLTF_TYPE_VEC3) {
						memcpy(&samplerObject.output[i], outputPtr + i * 3 * sizeof(float), 3 * sizeof(float));
					} else if (outputAccessor.type == TINYGLTF_TYPE_VEC4) {
						memcpy(&samplerObject.output[i], outputPtr + i * 4 * sizeof(float), 4 * sizeof(float));
					} else {
						std::cout << "Unsupport accessor type ..." << std::endl;
					}

				}

				animationObject.samplers.push_back(samplerObject);			
			}

			animationObjects.push_back(animationObject);
		}
		return animationObjects;
	}

	void MyBot::updateAnimation(
		const tinygltf::Model &model, 
		const tinygltf::Animation &anim, 
		const AnimationObject &animationObject, 
		float time,
		std::vector<glm::mat4> &nodeTransforms) 
	{
		// There are many channels so we have to accumulate the transforms 
		for (const auto &channel : anim.channels) {
			
			int targetNodeIndex = channel.target_node;
			const auto &sampler = anim.samplers[channel.sampler];
			
			// Access output (value) data for the channel
			const tinygltf::Accessor &outputAccessor = model.accessors[sampler.output];
			const tinygltf::BufferView &outputBufferView = model.bufferViews[outputAccessor.bufferView];
			const tinygltf::Buffer &outputBuffer = model.buffers[outputBufferView.buffer];

			// Calculate current animation time (wrap if necessary)
			const std::vector<float> &times = animationObject.samplers[channel.sampler].input;
			float animationTime = fmod(time, times.back());
			
			// ----------------------------------------------------------
			// TODO: Find a keyframe for getting animation data 
			// ----------------------------------------------------------
			int keyframeIndex = findKeyframeIndex(times, animationTime);

			const unsigned char *outputPtr = &outputBuffer.data[outputBufferView.byteOffset + outputAccessor.byteOffset];

			// -----------------------------------------------------------
			// TODO: Add interpolation for smooth animation
			// -----------------------------------------------------------
			float t0 = times[keyframeIndex];
			float t1 = times[keyframeIndex + 1];
			float factor = (t1 > t0) ? (animationTime - t0) / (t1 - t0) : 0.0f;

			if (channel.target_path == "translation") {
				glm::vec3 translation0, translation1;
				memcpy(&translation0, outputPtr + keyframeIndex * 3 * sizeof(float), 3 * sizeof(float));
				memcpy(&translation1, outputPtr + (keyframeIndex + 1) * 3 * sizeof(float), 3 * sizeof(float));

				glm::vec3 translation = glm::mix(translation0, translation1, factor);
				nodeTransforms[targetNodeIndex] = glm::translate(nodeTransforms[targetNodeIndex], translation);
			} else if (channel.target_path == "rotation") {
				glm::quat rotation0, rotation1;
				memcpy(&rotation0, outputPtr + keyframeIndex * 4 * sizeof(float), 4 * sizeof(float));
				memcpy(&rotation1, outputPtr + (keyframeIndex + 1) * 4 * sizeof(float), 4 * sizeof(float));

				glm::quat rotation = glm::normalize(glm::slerp(rotation0, rotation1, factor));
				nodeTransforms[targetNodeIndex] *= glm::mat4_cast(rotation);
			} else if (channel.target_path == "scale") {
				glm::vec3 scale0, scale1;
				memcpy(&scale0, outputPtr + keyframeIndex * 3 * sizeof(float), 3 * sizeof(float));
				memcpy(&scale1, outputPtr + (keyframeIndex + 1) * 3 * sizeof(float), 3 * sizeof(float));

				glm::vec3 scale = glm::mix(scale0, scale1, factor);
				nodeTransforms[targetNodeIndex] = glm::scale(nodeTransforms[targetNodeIndex], scale);
			}
		}
	}

	void MyBot::updateSkinning(const std::vector<glm::mat4> &nodeTransforms) {

		// -------------------------------------------------
		// TODO: Recompute joint matrices 
		// -------------------------------------------------
		const tinygltf::Skin &skin = model.skins[0];
		int rootNodeIndex = skin.joints[0];
		glm::mat4 parentTransform(1.0f);
		std::vector<glm::mat4> globalNodeTransforms(model.nodes.size(), glm::mat4(1.0f));
		computeGlobalNodeTransform(model, nodeTransforms, rootNodeIndex, parentTransform, globalNodeTransforms);

		for (size_t j = 0; j < skin.joints.size(); j++) {
			int nodeIndex = skin.joints[j];
			skinObjects[0].globalJointTransforms[j] = globalNodeTransforms[nodeIndex];
			skinObjects[0].jointMatrices[j] = skinObjects[0].globalJointTransforms[j] * skinObjects[0].inverseBindMatrices[j];
		}
	}

	void MyBot::turnJoint(const std::string &name, float degrees, glm::vec3 axis) {
		for (size_t i = 0; i < model.nodes.size(); ++i) {
			if (model.nodes[i].name == name) {
				standingPose[i] = glm::rotate(standingPose[i], glm::radians(degrees), axis);
			}
		}
	}

	// The model's rest pose stands straight with both arms stretched out to the sides (a T-pose).
	// Turning an arm joint around its Z axis lowers the arm, turning it around X moves it forwards.
	void MyBot::prepareStandingPose() {
		standingPose = std::vector<glm::mat4>(model.nodes.size(), glm::mat4(1.0f));
		computeLocalNodeTransform(model, model.skins[0].joints[0], standingPose);

		glm::vec3 xAxis(1.0f, 0.0f, 0.0f), zAxis(0.0f, 0.0f, 1.0f);
		turnJoint("LeftArm", -72.0f, zAxis);
		turnJoint("LeftForeArm", 20.0f, xAxis);
		turnJoint("RightArm", 50.0f, zAxis);
		turnJoint("RightForeArm", 65.0f, xAxis);

		// The right arm, from the shoulder to the fingers, ignores the clip and keeps holding the lantern
		clipWeight = std::vector<float>(model.nodes.size(), 1.0f);
		for (size_t i = 0; i < model.nodes.size(); ++i) {
			if (model.nodes[i].name == "RightShoulder") {
				ignoreClip((int)i);
			}
		}
	}

	void MyBot::ignoreClip(int nodeIndex) {
		clipWeight[nodeIndex] = 0.0f;
		for (int childIndex : model.nodes[nodeIndex].children) {
			ignoreClip(childIndex);
		}
	}

	// In the clip the character runs around a big circle. main.cpp moves the character instead, so take
	// out the movement over the ground, the turning and the lean into the turn. What stays is the
	// up and down movement of the hips.
	void MyBot::keepInPlace(glm::mat4 &hips) {
		glm::vec3 forward = glm::mat3(hips) * glm::vec3(0.0f, 0.0f, 1.0f);
		float heading = atan2(forward.x, forward.z);
		float height = hips[3].y - clipGroundHeight;

		hips = glm::rotate(glm::mat4(1.0f), -heading, glm::vec3(0.0f, 1.0f, 0.0f)) * hips;
		hips = glm::rotate(glm::mat4(1.0f), glm::radians(clipLean), glm::vec3(0.0f, 0.0f, 1.0f)) * hips;
		hips[3] = glm::vec4(0.0f, height, 0.0f, 1.0f);
	}

	// Same interpolation as between two keyframes: mix for the translation, slerp for the rotation
	glm::mat4 MyBot::blendTransforms(const glm::mat4 &from, const glm::mat4 &to, float amount) {
		glm::vec3 translation = glm::mix(glm::vec3(from[3]), glm::vec3(to[3]), amount);
		glm::quat rotation = glm::slerp(glm::quat_cast(from), glm::quat_cast(to), amount);
		return glm::translate(glm::mat4(1.0f), translation) * glm::mat4_cast(rotation);
	}

	// walkAmount: 0 = standing still, 1 = walking, in between = a blend of both poses
	void MyBot::update(float time, float walkAmount) {

		// -------------------------------------------------
		// TODO: your code here 
		// -------------------------------------------------
		if (model.animations.size() > 0) {
			const tinygltf::Animation &animation = model.animations[0];
			const AnimationObject &animationObject = animationObjects[0];

			// Repeat the part of the clip between loopStart and loopEnd (time can also run backwards)
			float loopLength = loopEnd - loopStart;
			float clipTime = loopStart + time - loopLength * floor(time / loopLength);

			std::vector<glm::mat4> nodeTransforms(model.nodes.size(), glm::mat4(1.0f));
			updateAnimation(model, animation, animationObject, clipTime, nodeTransforms);
			keepInPlace(nodeTransforms[model.skins[0].joints[0]]);

			for (size_t i = 0; i < nodeTransforms.size(); ++i) {
				nodeTransforms[i] = blendTransforms(standingPose[i], nodeTransforms[i], walkAmount * clipWeight[i]);
			}
			updateSkinning(nodeTransforms);
		}
	}

	bool MyBot::loadModel(tinygltf::Model &model, const char *filename) {
		tinygltf::TinyGLTF loader;
		std::string err;
		std::string warn;

		std::string pathStr(filename);
		bool res = false;
		if (pathStr.size() >= 4 && pathStr.substr(pathStr.size() - 4) == ".glb") {
			res = loader.LoadBinaryFromFile(&model, &err, &warn, filename);
		} else {
			res = loader.LoadASCIIFromFile(&model, &err, &warn, filename);
		}

		if (!warn.empty()) {
			std::cout << "WARN: " << warn << std::endl;
		}

		if (!err.empty()) {
			std::cout << "ERR: " << err << std::endl;
		}

		if (!res)
			std::cout << "Failed to load glTF: " << filename << std::endl;
		else
			std::cout << "Loaded glTF: " << filename << std::endl;

		return res;
	}

	void MyBot::initialize(const char *filename, GLuint gBufferSkinnedProgramID, glm::vec3 startPos, glm::vec3 modelScale) {
		position = startPos;
		scale = modelScale;
		programID = gBufferSkinnedProgramID;

		// Modify your path if needed
		if (!loadModel(model, filename)) {
			return;
		}

		// Prepare buffers for rendering 
		primitiveObjects = bindModel(model);

		// Prepare joint matrices
		skinObjects = prepareSkinning(model);

		// Prepare animation data 
		animationObjects = prepareAnimation(model);

		// Prepare the pose for standing still
		if (!model.skins.empty()) {
			prepareStandingPose();
		}

		// Auto-detect right hand joint in skeleton for attaching the lantern
		if (!model.skins.empty()) {
			const tinygltf::Skin &skin = model.skins[0];
			for (size_t j = 0; j < skin.joints.size(); ++j) {
				const std::string &jointName = model.nodes[skin.joints[j]].name;
				if (jointName.find("RightHand") != std::string::npos ||
					jointName.find("Hand_R") != std::string::npos ||
					jointName.find("hand_r") != std::string::npos) {
					handJointIndex = (int)j;
					break;
				}
			}
			// Fallback to mid-skeleton upper-limb joint if unnamed
			if (handJointIndex < 0 && !skin.joints.empty()) {
				handJointIndex = (int)(skin.joints.size() / 2);
			}
		}

		// Load embedded/referenced baseColor texture if present in the glTF
		if (!model.images.empty() && model.images[0].width > 0 && model.images[0].height > 0) {
			const tinygltf::Image &img = model.images[0];
			GLenum format = (img.component == 4) ? GL_RGBA : GL_RGB;

			glGenTextures(1, &textureID);
			glBindTexture(GL_TEXTURE_2D, textureID);
			glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
			glTexImage2D(GL_TEXTURE_2D, 0, format, img.width, img.height, 0, format, GL_UNSIGNED_BYTE, img.image.data());
			glGenerateMipmap(GL_TEXTURE_2D);

			useTexture = true;
			baseColor = glm::vec3(1.0f);
		}

		// Get a handle for GLSL variables (skinned_gbuffer.vert + gbuffer.frag)
		mvpMatrixID = glGetUniformLocation(programID, "MVP");
		modelMatrixID = glGetUniformLocation(programID, "Model");
		jointMatricesID = glGetUniformLocation(programID, "jointMatrices");
		useTextureID = glGetUniformLocation(programID, "useTexture");
		baseColorID = glGetUniformLocation(programID, "baseColor");
		emissiveColorID = glGetUniformLocation(programID, "emissiveColor");
		materialReflectivityID = glGetUniformLocation(programID, "materialReflectivity");
		textureSamplerID = glGetUniformLocation(programID, "textureSampler");

		skeleton.initialize();
	}

	void MyBot::bindMesh(std::vector<PrimitiveObject> &primitiveObjects,
				tinygltf::Model &model, tinygltf::Mesh &mesh) {

		std::map<int, GLuint> vbos;
		for (size_t i = 0; i < model.bufferViews.size(); ++i) {
			const tinygltf::BufferView &bufferView = model.bufferViews[i];

			int target = bufferView.target;
			
			if (bufferView.target == 0) { 
				// The bufferView with target == 0 in our model refers to 
				// the skinning weights, for 25 joints, each 4x4 matrix (16 floats), totaling to 400 floats or 1600 bytes. 
				// So it is considered safe to skip the warning.
				//std::cout << "WARN: bufferView.target is zero" << std::endl;
				continue;
			}

			const tinygltf::Buffer &buffer = model.buffers[bufferView.buffer];
			GLuint vbo;
			glGenBuffers(1, &vbo);
			glBindBuffer(target, vbo);
			glBufferData(target, bufferView.byteLength,
						&buffer.data.at(0) + bufferView.byteOffset, GL_STATIC_DRAW);
			
			vbos[i] = vbo;
		}

		// Each mesh can contain several primitives (or parts), each we need to 
		// bind to an OpenGL vertex array object
		for (size_t i = 0; i < mesh.primitives.size(); ++i) {

			tinygltf::Primitive primitive = mesh.primitives[i];
			tinygltf::Accessor indexAccessor = model.accessors[primitive.indices];

			GLuint vao;
			glGenVertexArrays(1, &vao);
			glBindVertexArray(vao);

			for (auto &attrib : primitive.attributes) {
				tinygltf::Accessor accessor = model.accessors[attrib.second];
				int byteStride =
					accessor.ByteStride(model.bufferViews[accessor.bufferView]);
				glBindBuffer(GL_ARRAY_BUFFER, vbos[accessor.bufferView]);

				int size = 1;
				if (accessor.type != TINYGLTF_TYPE_SCALAR) {
					size = accessor.type;
				}

				int vaa = -1;
				if (attrib.first.compare("POSITION") == 0) vaa = 0;
				if (attrib.first.compare("NORMAL") == 0) vaa = 1;
				if (attrib.first.compare("TEXCOORD_0") == 0) vaa = 2;
				if (attrib.first.compare("JOINTS_0") == 0) vaa = 3;
				if (attrib.first.compare("WEIGHTS_0") == 0) vaa = 4;
				if (vaa > -1) {
					glEnableVertexAttribArray(vaa);
					glVertexAttribPointer(vaa, size, accessor.componentType,
										accessor.normalized ? GL_TRUE : GL_FALSE,
										byteStride, BUFFER_OFFSET(accessor.byteOffset));
				} else {
					std::cout << "vaa missing: " << attrib.first << std::endl;
				}
			}

			// Record VAO for later use
			PrimitiveObject primitiveObject;
			primitiveObject.vao = vao;
			primitiveObject.vbos = vbos;
			primitiveObjects.push_back(primitiveObject);

			glBindVertexArray(0);
		}
	}

	void MyBot::bindModelNodes(std::vector<PrimitiveObject> &primitiveObjects, 
						tinygltf::Model &model,
						tinygltf::Node &node) {
		// Bind buffers for the current mesh at the node
		if ((node.mesh >= 0) && (node.mesh < model.meshes.size())) {
			bindMesh(primitiveObjects, model, model.meshes[node.mesh]);
		}

		// Recursive into children nodes
		for (size_t i = 0; i < node.children.size(); i++) {
			assert((node.children[i] >= 0) && (node.children[i] < model.nodes.size()));
			bindModelNodes(primitiveObjects, model, model.nodes[node.children[i]]);
		}
	}

	std::vector<MyBot::PrimitiveObject> MyBot::bindModel(tinygltf::Model &model) {
		std::vector<PrimitiveObject> primitiveObjects;

		const tinygltf::Scene &scene = model.scenes[model.defaultScene];
		for (size_t i = 0; i < scene.nodes.size(); ++i) {
			assert((scene.nodes[i] >= 0) && (scene.nodes[i] < model.nodes.size()));
			bindModelNodes(primitiveObjects, model, model.nodes[scene.nodes[i]]);
		}

		return primitiveObjects;
	}

	void MyBot::drawMesh(const std::vector<PrimitiveObject> &primitiveObjects,
				tinygltf::Model &model, tinygltf::Mesh &mesh) {
		
		for (size_t i = 0; i < mesh.primitives.size(); ++i) 
		{
			GLuint vao = primitiveObjects[i].vao;
			std::map<int, GLuint> vbos = primitiveObjects[i].vbos;

			glBindVertexArray(vao);

			tinygltf::Primitive primitive = mesh.primitives[i];
			tinygltf::Accessor indexAccessor = model.accessors[primitive.indices];

			// Colour of this part of the character, from its glTF material
			if (primitive.material >= 0) {
				const std::vector<double> &factor = model.materials[primitive.material].pbrMetallicRoughness.baseColorFactor;
				glUniform3f(baseColorID, factor[0], factor[1], factor[2]);
			}

			glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, vbos.at(indexAccessor.bufferView));

			glDrawElements(primitive.mode, indexAccessor.count,
						indexAccessor.componentType,
						BUFFER_OFFSET(indexAccessor.byteOffset));

			glBindVertexArray(0);
		}
	}

	void MyBot::drawModelNodes(const std::vector<PrimitiveObject>& primitiveObjects,
						tinygltf::Model &model, tinygltf::Node &node) {
		// Draw the mesh at the node, and recursively do so for children nodes
		if ((node.mesh >= 0) && (node.mesh < model.meshes.size())) {
			drawMesh(primitiveObjects, model, model.meshes[node.mesh]);
		}
		for (size_t i = 0; i < node.children.size(); i++) {
			drawModelNodes(primitiveObjects, model, model.nodes[node.children[i]]);
		}
	}
	void MyBot::drawModel(const std::vector<PrimitiveObject>& primitiveObjects,
				tinygltf::Model &model) {
		// Draw all nodes
		const tinygltf::Scene &scene = model.scenes[model.defaultScene];
		for (size_t i = 0; i < scene.nodes.size(); ++i) {
			drawModelNodes(primitiveObjects, model, model.nodes[scene.nodes[i]]);
		}
	}

	glm::mat4 MyBot::getModelMatrix() const {
		glm::mat4 modelMatrix = glm::mat4(1.0f);
		modelMatrix = glm::translate(modelMatrix, position);
		modelMatrix = glm::rotate(modelMatrix, glm::radians(rotationY), glm::vec3(0.0f, 1.0f, 0.0f));
		modelMatrix = glm::scale(modelMatrix, scale);
		return modelMatrix;
	}

	glm::mat4 MyBot::getHandWorldTransform() const {
		glm::mat4 worldMat = getModelMatrix();
		if (!skinObjects.empty() && handJointIndex >= 0 && handJointIndex < (int)skinObjects[0].globalJointTransforms.size()) {
			worldMat = worldMat * skinObjects[0].globalJointTransforms[handJointIndex];
			// The joint is at the wrist, the fingers are further along its Y axis
			worldMat = glm::translate(worldMat, glm::vec3(0.0f, 4.5f, 0.0f));
		}
		return worldMat;
	}

	glm::vec3 MyBot::getHandWorldPosition() const {
		glm::mat4 handMat = getHandWorldTransform();
		return glm::vec3(handMat[3]);
	}

	void MyBot::render(glm::mat4 cameraMatrix) {
		if (primitiveObjects.empty() || skinObjects.empty()) {
			return;
		}

		glUseProgram(programID);
		
		// Set camera & world model transform
		glm::mat4 modelMatrix = getModelMatrix();
		glm::mat4 mvp = cameraMatrix * modelMatrix;
		glUniformMatrix4fv(mvpMatrixID, 1, GL_FALSE, &mvp[0][0]);
		glUniformMatrix4fv(modelMatrixID, 1, GL_FALSE, &modelMatrix[0][0]);

		// -----------------------------------------------------------------
		// TODO: Set animation data for linear blend skinning in shader
		// -----------------------------------------------------------------

		glUniformMatrix4fv(jointMatricesID,skinObjects[0].jointMatrices.size(),GL_FALSE,glm::value_ptr(skinObjects[0].jointMatrices[0]));

		// -----------------------------------------------------------------

		// Set G-Buffer material uniforms
		glUniform1i(useTextureID, useTexture ? 1 : 0);
		glUniform3fv(baseColorID, 1, &baseColor[0]);
		glm::vec3 zeroEmissive(0.0f);
		glUniform3fv(emissiveColorID, 1, &zeroEmissive[0]);
		glUniform1f(materialReflectivityID, 0.0f);

		if (useTexture && textureID != 0) {
			glActiveTexture(GL_TEXTURE0);
			glBindTexture(GL_TEXTURE_2D, textureID);
			glUniform1i(textureSamplerID, 0);
		}

		// Draw the GLTF model
		drawModel(primitiveObjects, model);

		// Optional debug skeleton overlay (from lab4_skeleton.cpp)
		if (showSkeleton && !model.skins.empty()) {
			const tinygltf::Skin &skin = model.skins[0];
			std::vector<glm::mat4> nodeGlobalTransforms(model.nodes.size(), glm::mat4(1.0f));
			for (size_t j = 0; j < skin.joints.size(); ++j) {
				nodeGlobalTransforms[skin.joints[j]] = skinObjects[0].globalJointTransforms[j];
			}
			skeleton.renderSkeleton(model, skin, nodeGlobalTransforms, mvp);
		}
	}

	void MyBot::cleanup() {
		for (size_t i = 0; i < primitiveObjects.size(); ++i) {
			glDeleteVertexArrays(1, &primitiveObjects[i].vao);
		}
		if (textureID != 0) {
			glDeleteTextures(1, &textureID);
		}
		skeleton.cleanup();
	}