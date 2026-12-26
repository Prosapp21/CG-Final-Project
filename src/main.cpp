// Snowy forest: first-person walk with a hand-held lantern.
//
// Controls: WASD / arrows = walk, Shift = run, mouse = look, P = screenshot, Esc = quit

#include <glad/gl.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include "graphics/gbuffer.h"
#include "render/shader.h"
#include "world/chunk_manager.h"
#include "world/custom_model.h"

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <iostream>

namespace {
    // The program starts in the build folder. The labs open files with "../"; here we
    // step up until the assets folder is visible, so every path can start at the project folder.
    bool enterProjectFolder() {
        for (int i = 0; i < 4; ++i) {
            if (std::filesystem::exists("assets/models")) return true;
            std::filesystem::current_path("..");
        }
        return false;
    }

    const float EYE_HEIGHT = 1.7f;
    const float WALK_SPEED = 4.0f;
    const float RUN_SPEED = 10.0f;
    const float PLAYER_RADIUS = 0.4f;
    const float MOUSE_SENSITIVITY = 0.1f;

    const glm::vec3 LANTERN_COLOR(4.0f, 2.4f, 1.1f);
    const glm::vec3 MOONLIGHT(0.035f, 0.05f, 0.09f);

    struct Player {
        glm::vec3 feet = glm::vec3(0.0f);
        float yaw = -90.0f;   // degrees, -90 looks along -Z
        float pitch = -5.0f;

        glm::vec3 eye() const { return feet + glm::vec3(0.0f, EYE_HEIGHT, 0.0f); }

        glm::vec3 lookDirection() const {
            float y = glm::radians(yaw), p = glm::radians(pitch);
            return glm::vec3(std::cos(y) * std::cos(p), std::sin(p), std::sin(y) * std::cos(p));
        }
    };

    Player player;
    bool hasLastMouse = false;
    double lastMouseX = 0.0, lastMouseY = 0.0;
    bool screenshotRequested = false;

    void onMouseMove(GLFWwindow*, double x, double y) {
        if (hasLastMouse) {
            player.yaw += (float)(x - lastMouseX) * MOUSE_SENSITIVITY;
            player.pitch -= (float)(y - lastMouseY) * MOUSE_SENSITIVITY;
            player.pitch = std::max(-89.0f, std::min(89.0f, player.pitch));
        }
        hasLastMouse = true;
        lastMouseX = x;
        lastMouseY = y;
    }

    void onKey(GLFWwindow* window, int key, int, int action, int) {
        if (action != GLFW_PRESS) return;
        if (key == GLFW_KEY_ESCAPE) glfwSetWindowShouldClose(window, GL_TRUE);
        if (key == GLFW_KEY_P) screenshotRequested = true;
    }

    bool isDown(GLFWwindow* window, int key, int alternative) {
        return glfwGetKey(window, key) == GLFW_PRESS || glfwGetKey(window, alternative) == GLFW_PRESS;
    }

    // Pushes the player out of tree trunks and rocks, treating each as a circle on the ground
    void resolveCollisions(const ChunkManager &world) {
        for (const auto &chunk : world.activeChunks) {
            for (const WorldObject &obj : chunk.second) {
                bool isTrunk = obj.type == 1;
                bool isRock = obj.type == 0 && obj.position.y > 0.0f; // ground and ice tiles sit below 0
                if (!isTrunk && !isRock) continue;

                float minDist = std::max(obj.scale.x, obj.scale.z) + PLAYER_RADIUS;
                glm::vec2 away(player.feet.x - obj.position.x, player.feet.z - obj.position.z);
                float dist = glm::length(away);
                if (dist < minDist && dist > 0.0001f) {
                    away *= minDist / dist;
                    player.feet.x = obj.position.x + away.x;
                    player.feet.z = obj.position.z + away.y;
                }
            }
        }
    }

    void walk(GLFWwindow* window, const ChunkManager &world, float dt) {
        float yaw = glm::radians(player.yaw);
        glm::vec3 forward(std::cos(yaw), 0.0f, std::sin(yaw));
        glm::vec3 right(-forward.z, 0.0f, forward.x);

        glm::vec3 move(0.0f);
        if (isDown(window, GLFW_KEY_W, GLFW_KEY_UP)) move += forward;
        if (isDown(window, GLFW_KEY_S, GLFW_KEY_DOWN)) move -= forward;
        if (isDown(window, GLFW_KEY_D, GLFW_KEY_RIGHT)) move += right;
        if (isDown(window, GLFW_KEY_A, GLFW_KEY_LEFT)) move -= right;

        if (glm::length(move) > 0.0f) {
            float speed = isDown(window, GLFW_KEY_LEFT_SHIFT, GLFW_KEY_RIGHT_SHIFT) ? RUN_SPEED : WALK_SPEED;
            player.feet += glm::normalize(move) * speed * dt;
        }
        resolveCollisions(world);
    }

    // Holds the lantern at the lower right of the view
    glm::mat4 lanternMatrix() {
        glm::vec3 forward = player.lookDirection();
        glm::vec3 right = glm::normalize(glm::cross(forward, glm::vec3(0.0f, 1.0f, 0.0f)));
        glm::vec3 up = glm::cross(right, forward);
        glm::vec3 position = player.eye() + forward * 0.9f + right * 0.45f - up * 0.3f;

        glm::mat4 m = glm::translate(glm::mat4(1.0f), position);
        return glm::rotate(m, glm::radians(-player.yaw), glm::vec3(0.0f, 1.0f, 0.0f));
    }
}

int main() {
    if (!enterProjectFolder()) {
        std::cerr << "Could not find the assets folder. Run the program from inside the project." << std::endl;
        return 1;
    }

    if (!glfwInit()) {
        std::cerr << "Failed to initialize GLFW." << std::endl;
        return 1;
    }
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE); // required on macOS
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(1024, 768, "Snowy Forest", NULL, NULL);
    if (!window) {
        std::cerr << "Failed to open a window with OpenGL 3.3." << std::endl;
        glfwTerminate();
        return 1;
    }
    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);

    if (!gladLoadGL(glfwGetProcAddress)) {
        std::cerr << "Failed to load OpenGL functions." << std::endl;
        glfwTerminate();
        return 1;
    }

    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
    glfwSetCursorPosCallback(window, onMouseMove);
    glfwSetKeyCallback(window, onKey);
    glPixelStorei(GL_PACK_ALIGNMENT, 1); // screenshots of any width

    GLuint gBufferProgram = LoadShadersFromFile("src/shaders/gbuffer.vert", "src/shaders/gbuffer.frag");
    GLuint presentProgram = LoadShadersFromFile("src/shaders/present.vert", "src/shaders/present.frag");

    // The framebuffer is larger than the window on Retina screens
    int width, height;
    glfwGetFramebufferSize(window, &width, &height);

    RenderPipeline pipeline;
    CustomModel lantern;
    if (gBufferProgram == 0 || presentProgram == 0 ||
        !pipeline.initialize(width, height) ||
        !lantern.initialize("assets/models/lamp/lamp.gltf", gBufferProgram)) {
        std::cerr << "Failed to set up the scene." << std::endl;
        glfwTerminate();
        return 1;
    }

    // The flame's orange outer shell isn't auto-detected as emissive, so it would render dark
    const int FLAME_SHELL_PRIMITIVE = 5;
    lantern.setPrimitiveEmissive(FLAME_SHELL_PRIMITIVE, glm::vec3(5.0f, 1.4f, 0.15f));

    ChunkManager world;
    world.initialize(gBufferProgram);

    GLint cameraPosID = glGetUniformLocation(gBufferProgram, "cameraPos");
    GLint candleLightPosID = glGetUniformLocation(gBufferProgram, "candleLightPos");
    GLint candleIntensityID = glGetUniformLocation(gBufferProgram, "candleIntensity");

    glUseProgram(presentProgram);
    glUniform1i(glGetUniformLocation(presentProgram, "directHDR"), 0);
    glUniform1i(glGetUniformLocation(presentProgram, "albedo"), 1);
    glUniform3fv(glGetUniformLocation(presentProgram, "ambient"), 1, &MOONLIGHT[0]);

    double lastTime = glfwGetTime();
    while (!glfwWindowShouldClose(window)) {
        glfwPollEvents();

        double now = glfwGetTime();
        float dt = std::min((float)(now - lastTime), 0.1f); // no big jumps after a pause
        lastTime = now;

        int fbWidth, fbHeight;
        glfwGetFramebufferSize(window, &fbWidth, &fbHeight);
        if (fbWidth == 0 || fbHeight == 0) continue; // minimized
        if (fbWidth != width || fbHeight != height) {
            width = fbWidth;
            height = fbHeight;
            pipeline.cleanup();
            if (!pipeline.initialize(width, height)) break;
        }

        walk(window, world, dt);
        world.update(player.feet);

        glm::vec3 eye = player.eye();
        glm::mat4 view = glm::lookAt(eye, eye + player.lookDirection(), glm::vec3(0.0f, 1.0f, 0.0f));
        glm::mat4 projection = glm::perspective(glm::radians(60.0f), (float)width / (float)height, 0.1f, 1000.0f);
        glm::mat4 vp = projection * view;

        glm::mat4 lanternModel = lanternMatrix();
        glm::vec3 flame = lantern.getFlameWorldPosition(lanternModel);

        // 1. Geometry pass: fill the G-Buffer
        pipeline.bindGeometryPass();
        glEnable(GL_DEPTH_TEST);
        glUseProgram(gBufferProgram);
        glUniform3fv(cameraPosID, 1, &eye[0]);
        glUniform3fv(candleLightPosID, 1, &flame[0]);
        glUniform3fv(candleIntensityID, 1, &LANTERN_COLOR[0]);
        world.render(vp, eye);
        lantern.render(vp, lanternModel);

        // 2. Show the result on screen
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        glViewport(0, 0, width, height);
        glDisable(GL_DEPTH_TEST);
        glUseProgram(presentProgram);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, pipeline.gDirectHDR);
        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D, pipeline.gAlbedo);
        pipeline.renderQuad();

        if (screenshotRequested) {
            screenshotRequested = false;
            pipeline.saveScreenshot(0, width, height, "screenshot.png");
            std::cout << "Saved screenshot.png" << std::endl;
        }

        glfwSwapBuffers(window);
    }

    world.cleanup();
    lantern.cleanup();
    pipeline.cleanup();
    glDeleteProgram(gBufferProgram);
    glDeleteProgram(presentProgram);
    glfwTerminate();
    return 0;
}
