// Tracing the Unbounded World
// A character carries a lantern through an endless snowy forest at night.
//
// W / S          walk forwards / backwards
// A / D          turn left / right
// Shift          run
// Arrow keys     move the camera around the character (or drag with the left mouse button)
// Mouse wheel    move the camera closer or further away
// R              put the camera back behind the character
// Space          pause the character
// Esc            quit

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

#include <filesystem>
#include <iostream>
#include <iomanip>
#include <sstream>
#define _USE_MATH_DEFINES
#include <math.h>

static GLFWwindow *window;
static int windowWidth = 1024;
static int windowHeight = 768;

static void key_callback(GLFWwindow *window, int key, int scancode, int action, int mode);
static void cursor_callback(GLFWwindow *window, double xpos, double ypos);
static void scroll_callback(GLFWwindow *window, double xoffset, double yoffset);

// Camera
static glm::vec3 eye_center;
static glm::vec3 lookat;
static glm::vec3 up(0.0f, 1.0f, 0.0f);
static float FoV = 45.0f;
static float zNear = 0.1f;
static float zFar = 1000.0f;

// View control variables: the camera circles around the character
static float viewAzimuth = 0.0f;	// 0 = behind the character
static float viewPolar = 0.2f;		// how far the camera looks down from above
static float viewDistance = 5.0f;

// Lighting
static glm::vec3 candleIntensity(5.0f, 2.8f, 1.2f);
static glm::vec3 candleLightPos;

// Animation
static bool playAnimation = true;
static float walkingSpeed = 4.5f;	// playback speed of the clip
static float runningSpeed = 7.0f;
static float turningSpeed = 100.0f;	// degrees per second
static float clipSpeed = 0.4f;		// metres the character covers in one second of the clip

// The program starts in the build folder. Step up until the assets folder is visible,
// so that every path in the code can start at the project folder.
static bool enterProjectFolder()
{
	for (int i = 0; i < 4; ++i)
	{
		if (std::filesystem::exists("assets/models")) return true;
		std::filesystem::current_path("..");
	}
	return false;
}

int main(void)
{
	if (!enterProjectFolder())
	{
		std::cerr << "Failed to find the assets folder." << std::endl;
		return -1;
	}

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
	glfwSetCursorPosCallback(window, cursor_callback);
	glfwSetScrollCallback(window, scroll_callback);

	// Load OpenGL functions, gladLoadGL returns the loaded version, 0 on error.
	int version = gladLoadGL(glfwGetProcAddress);
	if (version == 0)
	{
		std::cerr << "Failed to initialize OpenGL context." << std::endl;
		return -1;
	}

	glEnable(GL_DEPTH_TEST);
	glEnable(GL_CULL_FACE);

	// Load the shaders: static objects and the skinned character write the same G-Buffer
	GLuint gBufferProgramID = LoadShadersFromFile("src/shaders/gbuffer.vert", "src/shaders/gbuffer.frag");
	GLuint gBufferSkinnedProgramID = LoadShadersFromFile("src/shaders/skinned_gbuffer.vert", "src/shaders/gbuffer.frag");
	GLuint compositeProgramID = LoadShadersFromFile("src/shaders/quad.vert", "src/shaders/composite.frag");
	if (gBufferProgramID == 0 || gBufferSkinnedProgramID == 0 || compositeProgramID == 0)
	{
		std::cerr << "Failed to load shaders." << std::endl;
		glfwTerminate();
		return -1;
	}

	// G-Buffer, as large as the window
	int fbWidth, fbHeight;
	glfwGetFramebufferSize(window, &fbWidth, &fbHeight);
	RenderPipeline pipeline;
	if (!pipeline.initialize(fbWidth, fbHeight))
	{
		glfwTerminate();
		return -1;
	}

	// Infinite snowy forest and frozen lake
	ChunkManager chunkManager;
	chunkManager.initialize(gBufferProgramID);

	// Our 3D character
	MyBot bot;
	bot.initialize("assets/models/walker/bot.gltf", gBufferSkinnedProgramID);
	bot.rotationY = 180.0f; // Face forward along -Z

	// Hurricane lantern, hanging by its ring from the character's hand
	CustomModel lantern;
	if (bot.skinObjects.empty() || !lantern.initialize("assets/models/lamp/lamp.gltf", gBufferProgramID))
	{
		std::cerr << "Failed to load the models." << std::endl;
		glfwTerminate();
		return -1;
	}
	lantern.scale = glm::vec3(0.75f);
	lantern.handOffset = glm::vec3(0.0f, -0.17f, 0.0f);
	lantern.setPrimitiveEmissive(5, glm::vec3(5.0f, 1.4f, 0.15f)); // the orange outside of the flame

	// Camera setup
	glm::mat4 viewMatrix, projectionMatrix;
	float cameraRotationY = bot.rotationY;

	// Time and frame rate tracking
	static double lastTime = glfwGetTime();
	float time = 0.0f;			// Animation time
	float walkAmount = 0.0f;	// 0 = standing, 1 = walking forwards, -1 = walking backwards
	float fTime = 0.0f;			// Time for measuring fps
	unsigned long frames = 0;

	// Main loop
	do
	{
		// Make the G-Buffer follow the size of the window
		int newWidth, newHeight;
		glfwGetFramebufferSize(window, &newWidth, &newHeight);
		if (newWidth > 0 && newHeight > 0 && (newWidth != fbWidth || newHeight != fbHeight))
		{
			fbWidth = newWidth;
			fbHeight = newHeight;
			pipeline.cleanup();
			pipeline.initialize(fbWidth, fbHeight);
		}

		double currentTime = glfwGetTime();
		float deltaTime = float(currentTime - lastTime);
		lastTime = currentTime;
		float moveTime = glm::min(deltaTime, 0.1f); // no large steps after a slow frame

		// Update states for animation
		if (playAnimation)
		{
			float walk = 0.0f;
			float turn = 0.0f;
			if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) walk += 1.0f;
			if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) walk -= 1.0f;
			if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) turn += 1.0f;
			if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) turn -= 1.0f;
			float playbackSpeed = (glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS) ? runningSpeed : walkingSpeed;

			// Go from standing to walking and back in a moment, instead of all at once
			walkAmount += (walk - walkAmount) * glm::min(8.0f * moveTime, 1.0f);

			// The clip and the character advance together, so the feet do not slide over the snow
			float clipStep = playbackSpeed * walkAmount * moveTime;
			time += clipStep;
			bot.rotationY += turn * turningSpeed * moveTime;
			glm::vec3 forward(sin(glm::radians(bot.rotationY)), 0.0f, cos(glm::radians(bot.rotationY)));
			bot.position += forward * clipSpeed * clipStep;
			bot.position = chunkManager.resolveCollisions(bot.position, 0.35f);
			bot.update(time, glm::abs(walkAmount));
		}

		// Keep the forest going around the character
		chunkManager.update(bot.position);

		// The lantern hangs from the hand and turns with the character
		lantern.handRotationDeg.y = bot.rotationY;
		glm::mat4 lanternModelMatrix = lantern.computeHandAttachedMatrix(bot.getHandWorldTransform());
		candleLightPos = lantern.getFlameWorldPosition(lanternModelMatrix);

		// Third-person camera that follows the character and turns after it
		if (glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS) viewAzimuth -= 1.5f * moveTime;
		if (glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS) viewAzimuth += 1.5f * moveTime;
		if (glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS) viewPolar += 1.0f * moveTime;
		if (glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS) viewPolar -= 1.0f * moveTime;
		viewPolar = glm::clamp(viewPolar, 0.0f, 1.4f); // stay above the ground
		cameraRotationY += (bot.rotationY - cameraRotationY) * glm::min(5.0f * moveTime, 1.0f);

		float azimuth = glm::radians(cameraRotationY) + viewAzimuth;
		lookat = bot.position + glm::vec3(0.0f, 1.3f, 0.0f);
		eye_center.x = lookat.x - viewDistance * cos(viewPolar) * sin(azimuth);
		eye_center.y = lookat.y + viewDistance * sin(viewPolar);
		eye_center.z = lookat.z - viewDistance * cos(viewPolar) * cos(azimuth);

		viewMatrix = glm::lookAt(eye_center, lookat, up);
		projectionMatrix = glm::perspective(glm::radians(FoV), (float)fbWidth / fbHeight, zNear, zFar);
		glm::mat4 vp = projectionMatrix * viewMatrix;

		// -------------------------------------------------
		// Pass 1: Draw the scene into the G-Buffer
		// -------------------------------------------------
		pipeline.bindGeometryPass();

		GLuint sceneProgramIDs[2] = { gBufferProgramID, gBufferSkinnedProgramID };
		for (int i = 0; i < 2; ++i)
		{
			glUseProgram(sceneProgramIDs[i]);
			glUniform3fv(glGetUniformLocation(sceneProgramIDs[i], "cameraPos"), 1, &eye_center[0]);
			glUniform3fv(glGetUniformLocation(sceneProgramIDs[i], "candleLightPos"), 1, &candleLightPos[0]);
			glUniform3fv(glGetUniformLocation(sceneProgramIDs[i], "candleIntensity"), 1, &candleIntensity[0]);
		}

		chunkManager.render(vp, eye_center);
		bot.render(vp);
		lantern.render(vp, lanternModelMatrix);

		// -------------------------------------------------
		// Pass 2: Combine the G-Buffer on the screen
		// -------------------------------------------------
		glBindFramebuffer(GL_FRAMEBUFFER, 0);
		glViewport(0, 0, fbWidth, fbHeight);
		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

		glUseProgram(compositeProgramID);
		glActiveTexture(GL_TEXTURE0);
		glBindTexture(GL_TEXTURE_2D, pipeline.gDirectHDR);
		glUniform1i(glGetUniformLocation(compositeProgramID, "gDirectHDR"), 0);
		glActiveTexture(GL_TEXTURE1);
		glBindTexture(GL_TEXTURE_2D, pipeline.gAlbedo);
		glUniform1i(glGetUniformLocation(compositeProgramID, "gAlbedo"), 1);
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
	lantern.cleanup();
	bot.cleanup();
	chunkManager.cleanup();
	pipeline.cleanup();
	glDeleteProgram(gBufferProgramID);
	glDeleteProgram(gBufferSkinnedProgramID);
	glDeleteProgram(compositeProgramID);

	// Close OpenGL window and terminate GLFW
	glfwTerminate();

	return 0;
}

static void key_callback(GLFWwindow *window, int key, int scancode, int action, int mode)
{
	if (key == GLFW_KEY_R && action == GLFW_PRESS)
	{
		viewAzimuth = 0.0f;
		viewPolar = 0.2f;
		viewDistance = 5.0f;
	}

	if (key == GLFW_KEY_SPACE && action == GLFW_PRESS) {
		playAnimation = !playAnimation;
	}

	if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS)
		glfwSetWindowShouldClose(window, GL_TRUE);
}

static void cursor_callback(GLFWwindow *window, double xpos, double ypos)
{
	static double lastX = xpos;
	static double lastY = ypos;

	// Drag with the left mouse button to move the camera
	if (glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS)
	{
		viewAzimuth -= float(xpos - lastX) * 0.005f;
		viewPolar += float(ypos - lastY) * 0.005f;
	}
	lastX = xpos;
	lastY = ypos;
}

static void scroll_callback(GLFWwindow *window, double xoffset, double yoffset)
{
	viewDistance = glm::clamp(viewDistance - float(yoffset) * 0.5f, 1.5f, 15.0f);
}
