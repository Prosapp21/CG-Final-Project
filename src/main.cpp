#include <glad/gl.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <render/shader.h>

#include "graphics/gbuffer.h"
#include "animation/skinned_character.h"
#include "world/chunk_manager.h"
#include "world/custom_model.h"
#include "world/snow.h"
#include "raytracing/ray_tracer.h"

#include <vector>
#include <iostream>
#include <iomanip>
#include <sstream>
#define _USE_MATH_DEFINES
#include <math.h>

static GLFWwindow *window;
static int windowWidth = 1024;
static int windowHeight = 768;

static void key_callback(GLFWwindow *window, int key, int scancode, int action, int mode);

// Camera
glm::vec3 eye_center; // Not static, because the structs in the other files use it too
static glm::vec3 lookat;
static glm::vec3 up(0.0f, 1.0f, 0.0f);
static float FoV = 45.0f;
static float zNear = 0.1f;
static float zFar = 1000.0f;

// View Control Variables
static float viewAzimuth = 0.f;
static float viewPolar = 1.4f;
static float viewDistance = 5.0f;

// Lighting, the light is the flame of the lantern
glm::vec3 lightIntensity(5.0f, 2.7f, 1.0f);
glm::vec3 lightPosition;

glm::vec3 moonDirection = glm::normalize(glm::vec3(-0.45f, 0.38f, -0.75f));
 glm::vec3 moonIntensity(0.25f, 0.32f, 0.45f);

static glm::vec3 lightUp(0, 1, 0);
static int shadowMapWidth = 4096;
static int shadowMapHeight = 4096;
static float depthNear = 1.0f;
static float depthFar = 300.0f;

// Ray tracing
static bool rayTracing = true;

//Bloom
static bool bloom = true;

// Ambient occlusion: 0 = off, 1 = on, 2 = show only the occlusion
static int ambientOcclusion = 1;

// Falling snow
static bool snowing = true;

// Fog, 0 = off
float fogDensity = 0.015f;

// Animation 
static bool playAnimation = true;
static float playbackSpeed = 5.5f;
static float loopStart = 21.27f;	// The part of the animation that is a clean loop
static float loopEnd = 33.6f;

// Character control
static bool moveForward = false;
static bool moveBackward = false;
static bool turnLeft = false;
static bool turnRight = false;
static float walkSpeed = 0.52f;		// Meters per second of animation, so that the feet do not slide
static float turnSpeed = 100.0f;	// Degrees per second

// main() is adapted from lab4_character.cpp, the two render passes are from lab3_myscene.cpp,
// and the camera with the arrow keys is from lab2_building.cpp
int main(void)
{
	// Initialise GLFW
	if (!glfwInit())
	{
		std::cerr << "Failed to initialize GLFW." << std::endl;
		return -1;
	}

	glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
	glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
	glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE); // For MacOS
	glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
	glfwWindowHint(GLFW_RESIZABLE, GL_FALSE); // The G-Buffer has the size of the window

	// Open a window and create its OpenGL context
	window = glfwCreateWindow(windowWidth, windowHeight, "Tracing the Unbounded World", NULL, NULL);
	if (window == NULL)
	{
		std::cerr << "Failed to open a GLFW window." << std::endl;
		glfwTerminate();
		return -1;
	}
	glfwMakeContextCurrent(window);

	// Ensure we can capture the escape key being pressed below
	glfwSetInputMode(window, GLFW_STICKY_KEYS, GL_TRUE);
	glfwSetKeyCallback(window, key_callback);

	// Load OpenGL functions, gladLoadGL returns the loaded version, 0 on error.
	int version = gladLoadGL(glfwGetProcAddress);
	if (version == 0)
	{
		std::cerr << "Failed to initialize OpenGL context." << std::endl;
		return -1;
	}

	// Prepare the size of the G-Buffer. Usually this is the size of the window itself, but on some platforms like Mac this can be 2x the size of the window. Use glfwGetFramebufferSize to get the size properly.
	glfwGetFramebufferSize(window, &windowWidth, &windowHeight);

	glEnable(GL_DEPTH_TEST);
	glEnable(GL_CULL_FACE);

	// Our 3D character
	MyBot bot;
	bot.initialize();
	bot.rotationY = 180.0f; // Face forward along -Z

	// The lantern in the right hand of the character
	CustomModel lantern;
	lantern.initialize("../assets/models/lamp/lamp.gltf");
	lantern.scale = glm::vec3(0.75f);

	// The endless forest with the frozen lake
	ChunkManager chunkManager;
	chunkManager.initialize();

	// The falling snow
	Snow snow;
	snow.initialize();

	// The G-Buffer, and the shaders that draw it on the screen
	RenderPipeline pipeline;
	pipeline.initialize(windowWidth, windowHeight);
	GLuint compositeProgramID = LoadShadersFromFile("../src/shaders/quad.vert", "../src/shaders/composite.frag");
	GLuint toneMappingProgramID = LoadShadersFromFile("../src/shaders/quad.vert", "../src/shaders/tone_mapping.frag");

	// The ray tracer for the soft shadows of the lantern
	RayTracer rayTracer;
	rayTracer.initialize(bot, lantern, chunkManager);
	rayTracer.updateWorld(chunkManager);

	GLuint depthMapFBO;
	glGenFramebuffers(1, &depthMapFBO);

	GLuint depthMap;
	glGenTextures(1, &depthMap);
	glBindTexture(GL_TEXTURE_2D, depthMap);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT, shadowMapWidth, shadowMapHeight, 0, GL_DEPTH_COMPONENT, GL_FLOAT, NULL);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

	glBindFramebuffer(GL_FRAMEBUFFER, depthMapFBO);
	glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, depthMap, 0);
	glDrawBuffer(GL_NONE);
	glReadBuffer(GL_NONE);
	glBindFramebuffer(GL_FRAMEBUFFER, 0);

	// Camera setup
    glm::mat4 viewMatrix, projectionMatrix;
	projectionMatrix = glm::perspective(glm::radians(FoV), (float)windowWidth / windowHeight, zNear, zFar);
	float cameraAzimuth = viewAzimuth - glm::radians(bot.rotationY + 90.0f);
	float cameraPolar = viewPolar;

	// Time and frame rate tracking
	static double lastTime = glfwGetTime();
	float time = loopStart;		// Animation time 
	float fTime = 0.0f;			// Time for measuring fps
	unsigned long frames = 0;

	// Main loop
	do
	{
		// Update states for animation
        double currentTime = glfwGetTime();
        float deltaTime = float(currentTime - lastTime);
		lastTime = currentTime;

		if (playAnimation) {
			if (turnLeft) bot.rotationY += turnSpeed * deltaTime;
			if (turnRight) bot.rotationY -= turnSpeed * deltaTime;

			// 1 = walk forwards, -1 = walk backwards, 0 = stand still
			float direction = 0.0f;
			if (moveForward) direction += 1.0f;
			if (moveBackward) direction -= 1.0f;

			// Walking backwards plays the animation backwards
			time += deltaTime * playbackSpeed * direction;
			if (time > loopEnd) time -= loopEnd - loopStart;
			if (time < loopStart) time += loopEnd - loopStart;

			// Move in the direction that the character faces, and stay out of trees and rocks
			glm::vec3 forward(sin(glm::radians(bot.rotationY)), 0.0f, cos(glm::radians(bot.rotationY)));
			bot.position += forward * walkSpeed * deltaTime * playbackSpeed * direction;
			bot.position = chunkManager.resolveCollisions(bot.position, 0.35f);

			// Change smoothly between standing (0) and walking (1)
			bot.walkAmount = glm::mix(bot.walkAmount, glm::abs(direction), glm::min(8.0f * deltaTime, 1.0f));
			bot.update(time);

			snow.time += deltaTime;
		}

		// Create new chunks around the character and delete the ones far away
		chunkManager.update(bot.position);
		if (chunkManager.chunksChanged) rayTracer.updateWorld(chunkManager);

		// Hang the lantern on the hand, the light moves with its flame
		lantern.position = bot.getHandWorldPosition() + glm::vec3(0.0f, -0.17f, 0.0f);
		lantern.rotationY = bot.rotationY;
		lightPosition = lantern.getFlameWorldPosition();

		// Camera behind the character, it follows the character and the arrow keys smoothly
		cameraAzimuth = glm::mix(cameraAzimuth, viewAzimuth - glm::radians(bot.rotationY + 90.0f), glm::min(5.0f * deltaTime, 1.0f));
		cameraPolar = glm::mix(cameraPolar, viewPolar, glm::min(5.0f * deltaTime, 1.0f));
		lookat = bot.position + glm::vec3(0.0f, 1.3f, 0.0f);
		eye_center.y = lookat.y + viewDistance * cos(cameraPolar);
		eye_center.x = lookat.x + viewDistance * cos(cameraAzimuth);
		eye_center.z = lookat.z + viewDistance * sin(cameraAzimuth);

		// Rendering
		viewMatrix = glm::lookAt(eye_center, lookat, up);
		glm::mat4 vp = projectionMatrix * viewMatrix;

		// Pass 1: Shadow Map
		glm::vec3 shadowCenter = glm::floor(bot.position / chunkManager.tileSpacing + 0.5f) * chunkManager.tileSpacing;
		glm::mat4 lightProjection = glm::ortho(-120.0f, 120.0f, -75.0f, 75.0f, depthNear, depthFar);
		glm::mat4 lightView = glm::lookAt(shadowCenter + moonDirection * 150.0f, shadowCenter, lightUp);
		glm::mat4 lightSpaceMatrix = lightProjection * lightView;

		glViewport(0, 0, shadowMapWidth, shadowMapHeight);
		glBindFramebuffer(GL_FRAMEBUFFER, depthMapFBO);
		glClear(GL_DEPTH_BUFFER_BIT);
		chunkManager.render(lightSpaceMatrix, eye_center);
		bot.render(lightSpaceMatrix);
		lantern.render(lightSpaceMatrix);

		// Pass 2: G-Buffer
		pipeline.bindGeometryPass();
		chunkManager.render(vp, eye_center);
		bot.render(vp);
		lantern.render(vp);

		if (ambientOcclusion != 0) {
			pipeline.renderSSAO(projectionMatrix);
		}

		// Pass 3: Ray Tracing
		if (rayTracing) {
			pipeline.readGBufferForRayTracing(rayTracer.positions, rayTracer.normals);
			rayTracer.updateCharacter(bot);
			rayTracer.updateLantern(lantern);
			rayTracer.render(pipeline.rtWidth, pipeline.rtHeight);
			pipeline.uploadRayTracedBuffer(rayTracer.pixels);
		}
		

		// Pass 4: Light
		glBindFramebuffer(GL_FRAMEBUFFER, pipeline.compositeFBO);
		glViewport(0, 0, windowWidth, windowHeight);
		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
		glUseProgram(compositeProgramID);

		// Bind the direct light to Texture Unit 0
		glActiveTexture(GL_TEXTURE0);
		glBindTexture(GL_TEXTURE_2D, pipeline.gDirectHDR);
		glUniform1i(glGetUniformLocation(compositeProgramID, "gDirectHDR"), 0);

		// Bind the colors to Texture Unit 1
		glActiveTexture(GL_TEXTURE1);
		glBindTexture(GL_TEXTURE_2D, pipeline.gAlbedo);
		glUniform1i(glGetUniformLocation(compositeProgramID, "gAlbedo"), 1);

		// Bind the positions to Texture Unit 2
		glActiveTexture(GL_TEXTURE2);
		glBindTexture(GL_TEXTURE_2D, pipeline.gPosition);
		glUniform1i(glGetUniformLocation(compositeProgramID, "gPosition"), 2);

		// Bind the normals to Texture Unit 3
		glActiveTexture(GL_TEXTURE3);
		glBindTexture(GL_TEXTURE_2D, pipeline.gNormalMat);
		glUniform1i(glGetUniformLocation(compositeProgramID, "gNormalMat"), 3);

		// Bind the shadow map to Texture Unit 4
		glActiveTexture(GL_TEXTURE4);
		glBindTexture(GL_TEXTURE_2D, depthMap);
		glUniform1i(glGetUniformLocation(compositeProgramID, "shadowMap"), 4);

		// Bind the ray traced image to Texture Unit 5
		glActiveTexture(GL_TEXTURE5);
		glBindTexture(GL_TEXTURE_2D, pipeline.rayTracedTex);
		glUniform1i(glGetUniformLocation(compositeProgramID, "rayTracedTex"), 5);
		glUniform1i(glGetUniformLocation(compositeProgramID, "rayTracing"), rayTracing);

		// Bind the ambient occlusion to Texture Unit 6
		glActiveTexture(GL_TEXTURE6);
		glBindTexture(GL_TEXTURE_2D, pipeline.ssaoTex[0]);
		glUniform1i(glGetUniformLocation(compositeProgramID, "ssaoTex"), 6);
		glUniform1i(glGetUniformLocation(compositeProgramID, "ambientOcclusion"), ambientOcclusion);

		// Set the fog
		glUniform1f(glGetUniformLocation(compositeProgramID, "fogDensity"), fogDensity);

		// Set the moonlight
		glUniformMatrix4fv(glGetUniformLocation(compositeProgramID, "lightSpaceMatrix"), 1, GL_FALSE, &lightSpaceMatrix[0][0]);
		glUniform3fv(glGetUniformLocation(compositeProgramID, "moonDirection"), 1, &moonDirection[0]);
		glUniform3fv(glGetUniformLocation(compositeProgramID, "moonIntensity"), 1, &moonIntensity[0]);

		pipeline.renderQuad();

		// The falling snow, on top of the image
		if (snowing && ambientOcclusion != 2) {
			snow.render(vp, pipeline.gPosition);
		}

		// Pass 5: Bloom
		if (bloom) {
			pipeline.renderBloom();
		}

		// Pass 6: Final rendering with tone mapping and gamma correction
		glBindFramebuffer(GL_FRAMEBUFFER, 0);
		glViewport(0, 0, windowWidth, windowHeight);
		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
		glUseProgram(toneMappingProgramID);

		//bind theimage to Texture Unit 0
		glActiveTexture(GL_TEXTURE0);
		glBindTexture(GL_TEXTURE_2D, pipeline.compositeHDRTex);
		glUniform1i(glGetUniformLocation(toneMappingProgramID, "textureSampler"), 0);

		pipeline.renderQuad();

		// FPS tracking 
		// Count number of frames over a few seconds and take average
		frames++;
		fTime += deltaTime;
		if (fTime > 2.0f) {		
			float fps = frames / fTime;
			frames = 0;
			fTime = 0;
			
			std::stringstream stream;
			stream << std::fixed << std::setprecision(2) << "Tracing the Unbounded World | Frames per second (FPS): " << fps;
			glfwSetWindowTitle(window, stream.str().c_str());
		}

		// Swap buffers
		glfwSwapBuffers(window);
		glfwPollEvents();

	} // Check if the ESC key was pressed or the window was closed
	while (!glfwWindowShouldClose(window));

	// Clean up
	bot.cleanup();
	lantern.cleanup();
	chunkManager.cleanup();
	snow.cleanup();
	pipeline.cleanup();
	glDeleteProgram(compositeProgramID);
	glDeleteProgram(toneMappingProgramID);
	glDeleteFramebuffers(1, &depthMapFBO);
	glDeleteTextures(1, &depthMap);

	// Close OpenGL window and terminate GLFW
	glfwTerminate();

	return 0;
}

static void key_callback(GLFWwindow *window, int key, int scancode, int action, int mode)
{
	// Character: walk and turn while the key is held down
	if (key == GLFW_KEY_W) moveForward = (action == GLFW_REPEAT || action == GLFW_PRESS);
	if (key == GLFW_KEY_S) moveBackward = (action == GLFW_REPEAT || action == GLFW_PRESS);
	if (key == GLFW_KEY_A) turnLeft = (action == GLFW_REPEAT || action == GLFW_PRESS);
	if (key == GLFW_KEY_D) turnRight = (action == GLFW_REPEAT || action == GLFW_PRESS);

	// Camera
	if (key == GLFW_KEY_R && action == GLFW_PRESS)
	{
		viewAzimuth = 0.f;
		viewPolar = 1.4f;
		std::cout << "Reset." << std::endl;
	}

	if (key == GLFW_KEY_UP && (action == GLFW_REPEAT || action == GLFW_PRESS))
	{
		viewPolar -= 0.1f;
		if (viewPolar < 0.0f)
			viewPolar = 0.0f;
	}

	if (key == GLFW_KEY_DOWN && (action == GLFW_REPEAT || action == GLFW_PRESS))
	{
		viewPolar += 0.1f;
		if (viewPolar > 1.7f) // Stay above the ground
			viewPolar = 1.7f;
	}

	if (key == GLFW_KEY_LEFT && (action == GLFW_REPEAT || action == GLFW_PRESS))
	{
		viewAzimuth -= 0.1f;
	}

	if (key == GLFW_KEY_RIGHT && (action == GLFW_REPEAT || action == GLFW_PRESS))
	{
		viewAzimuth += 0.1f;
	}

	// Animation
	if (key == GLFW_KEY_E && action == GLFW_PRESS)
	{
		playbackSpeed += 1.0f;
		if (playbackSpeed > 10.0f) 
			playbackSpeed = 10.0f;
	}

	if (key == GLFW_KEY_Q && action == GLFW_PRESS)
    {
		playbackSpeed -= 1.0f;
		if (playbackSpeed < 1.0f) {
			playbackSpeed = 1.0f;
		}
	}

	if (key == GLFW_KEY_SPACE && action == GLFW_PRESS) {
		playAnimation = !playAnimation;
	}

	// Ray tracing on and off
	if (key == GLFW_KEY_T && action == GLFW_PRESS) {
		rayTracing = !rayTracing;
	}

	// Bloom on and off
	if (key == GLFW_KEY_B && action == GLFW_PRESS) {
		bloom = !bloom;
	}

	// Ambient occlusion: on, show only the occlusion, off
	if (key == GLFW_KEY_O && action == GLFW_PRESS) {
		ambientOcclusion = (ambientOcclusion + 1) % 3;
	}

	// Snow on and off
	if (key == GLFW_KEY_N && action == GLFW_PRESS) {
		snowing = !snowing;
	}

	// Fog on and off
	if (key == GLFW_KEY_F && action == GLFW_PRESS) {
		fogDensity = (fogDensity > 0.0f) ? 0.0f : 0.015f;
	}

	if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS)
		glfwSetWindowShouldClose(window, GL_TRUE);
}