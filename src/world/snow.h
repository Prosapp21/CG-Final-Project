#pragma once

#include <glad/gl.h>
#include <glm/glm.hpp>

#include <render/shader.h>

#include <vector>
#include <random>

// Camera and lighting, defined in main.cpp
extern glm::vec3 eye_center;
extern glm::vec3 lightPosition;
extern glm::vec3 lightIntensity;
extern glm::vec3 moonIntensity;

// Falling snow. Every flake is one point in a box around the camera, and snow.vert moves it
struct Snow {
    int numFlakes = 60000;
    float boxSize = 30.0f;
    float time = 0.0f;

    GLuint vertexArrayID, vertexBufferID;
    GLuint programID;

    void initialize() {
        // Every flake starts at a random place in the box
        std::mt19937 generator;
        std::uniform_real_distribution<float> random(0.0f, boxSize);
        std::vector<GLfloat> vertex_buffer_data;
        for (int i = 0; i < 3 * numFlakes; ++i) vertex_buffer_data.push_back(random(generator));

        glGenVertexArrays(1, &vertexArrayID);
        glBindVertexArray(vertexArrayID);

        glGenBuffers(1, &vertexBufferID);
        glBindBuffer(GL_ARRAY_BUFFER, vertexBufferID);
        glBufferData(GL_ARRAY_BUFFER, vertex_buffer_data.size() * sizeof(GLfloat), vertex_buffer_data.data(), GL_STATIC_DRAW);

        programID = LoadShadersFromFile("../src/shaders/snow.vert", "../src/shaders/snow.frag");
        glEnable(GL_PROGRAM_POINT_SIZE); // snow.vert sets the size of each point
    }

    void render(glm::mat4 cameraMatrix, GLuint gPosition) {
        glUseProgram(programID);
        glBindVertexArray(vertexArrayID);

        glEnableVertexAttribArray(0);
        glBindBuffer(GL_ARRAY_BUFFER, vertexBufferID);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 0, 0);

        glUniformMatrix4fv(glGetUniformLocation(programID, "VP"), 1, GL_FALSE, &cameraMatrix[0][0]);
        glUniform3fv(glGetUniformLocation(programID, "cameraPos"), 1, &eye_center[0]);
        glUniform1f(glGetUniformLocation(programID, "boxSize"), boxSize);
        glUniform1f(glGetUniformLocation(programID, "time"), time);

        // Set light data
        glUniform3fv(glGetUniformLocation(programID, "lightPosition"), 1, &lightPosition[0]);
        glUniform3fv(glGetUniformLocation(programID, "lightIntensity"), 1, &lightIntensity[0]);
        glUniform3fv(glGetUniformLocation(programID, "moonIntensity"), 1, &moonIntensity[0]);

        // Bind the positions to Texture Unit 0
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, gPosition);
        glUniform1i(glGetUniformLocation(programID, "gPosition"), 0);

        // The flakes are partly transparent
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glDrawArrays(GL_POINTS, 0, numFlakes);
        glDisable(GL_BLEND);

        glDisableVertexAttribArray(0);
    }

    void cleanup() {
        glDeleteBuffers(1, &vertexBufferID);
        glDeleteVertexArrays(1, &vertexArrayID);
        glDeleteProgram(programID);
    }
};
