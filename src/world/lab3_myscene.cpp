#include <glad/gl.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#define TINYGLTF_IMPLEMENTATION
#define STB_IMAGE_IMPLEMENTATION
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include <tiny_gltf.h>
#include <render/shader.h>
#include <vector>
#include <iostream>
#define _USE_MATH_DEFINES
#include <math.h>

#define BUFFER_OFFSET(i) ((char *)NULL + (i))

static GLFWwindow *window;
static int windowWidth = 1024;
static int windowHeight = 768;

static void key_callback(GLFWwindow *window, int key, int scancode, int action, int mode);
static void cursor_callback(GLFWwindow *window, double xpos, double ypos);

// Camera and Light Globals
static glm::vec3 eye_center(0.0f, 2.0f, 5.0f);
static glm::vec3 lookat(0.0f, 0.0f, 0.0f);
static glm::vec3 up(0.0f, 1.0f, 0.0f);
static float FoV = 45.0f;
static float zNear = 1.0f;
static float zFar = 1000.0f;

static glm::vec3 lightIntensity = glm::vec3(100.0f);
static glm::vec3 lightPosition(0.0f, 10.0f, 0.0f);
static glm::vec3 lightUp(0, 0, 1);
static int shadowMapWidth = 4096;
static int shadowMapHeight = 4096;
static float depthFoV = 100.0f;
static float depthNear = 1.0f;
static float depthFar = 100.0f;

static float maskRotationY = 0.0f;

struct CustomModel {
    GLuint mvpMatrixID, modelMatrixID, lightSpaceMatrixID, lightPositionID, lightIntensityID, shadowMapID, programID;
    tinygltf::Model model;

    struct PrimitiveObject {
        GLuint vao;
        std::map<int, GLuint> vbos;
        GLuint textureID;
    };
    std::vector<PrimitiveObject> primitiveObjects;

    bool loadModel(tinygltf::Model &model, const char *filename) {
        tinygltf::TinyGLTF loader;
        std::string err, warn;

        bool res = loader.LoadASCIIFromFile(&model, &err, &warn, filename);

        if (!res) std::cout << "Failed to load glTF: " << filename << std::endl;
        else std::cout << "Loaded glTF: " << filename << std::endl;
        return res;
    }

    void initialize(const char* filepath) {
        if (!loadModel(model, filepath)) return;
        primitiveObjects = bindModel(model);

        programID = LoadShadersFromFile("../lab3/myscene.vert", "../lab3/myscene.frag");
        mvpMatrixID = glGetUniformLocation(programID, "MVP");
        modelMatrixID = glGetUniformLocation(programID, "Model");
        lightSpaceMatrixID = glGetUniformLocation(programID, "lightSpaceMatrix");
        lightPositionID = glGetUniformLocation(programID, "lightPosition");
        lightIntensityID = glGetUniformLocation(programID, "lightIntensity");
        shadowMapID = glGetUniformLocation(programID, "shadowMap");
    }

    void bindMesh(std::vector<PrimitiveObject> &primitiveObjects, tinygltf::Model &model, tinygltf::Mesh &mesh) {
        std::map<int, GLuint> vbos;
        for (size_t i = 0; i < model.bufferViews.size(); ++i) {
            const tinygltf::BufferView &bufferView = model.bufferViews[i];
            int target = bufferView.target;
            if (target == 0) continue;
            const tinygltf::Buffer &buffer = model.buffers[bufferView.buffer];
            GLuint vbo;
            glGenBuffers(1, &vbo);
            glBindBuffer(target, vbo);
            glBufferData(target, bufferView.byteLength, &buffer.data.at(0) + bufferView.byteOffset, GL_STATIC_DRAW);
            vbos[i] = vbo;
        }

        for (size_t i = 0; i < mesh.primitives.size(); ++i) {
            tinygltf::Primitive primitive = mesh.primitives[i];
            GLuint vao;
            glGenVertexArrays(1, &vao);
            glBindVertexArray(vao);

            for (auto &attrib : primitive.attributes) {
                tinygltf::Accessor accessor = model.accessors[attrib.second];
                int byteStride = accessor.ByteStride(model.bufferViews[accessor.bufferView]);
                glBindBuffer(GL_ARRAY_BUFFER, vbos[accessor.bufferView]);

                int size = (accessor.type != TINYGLTF_TYPE_SCALAR) ? accessor.type : 1;
                int vaa = -1;

                if (attrib.first.compare("POSITION") == 0) vaa = 0;
                if (attrib.first.compare("TEXCOORD_0") == 0) vaa = 1;
                if (attrib.first.compare("NORMAL") == 0) vaa = 2; // FIXED: Now loading normals

                if (vaa > -1) {
                    glEnableVertexAttribArray(vaa);
                    glVertexAttribPointer(vaa, size, accessor.componentType, accessor.normalized ? GL_TRUE : GL_FALSE, byteStride, BUFFER_OFFSET(accessor.byteOffset));
                }
            }

            GLuint texid = 0;
            if (model.textures.size() > 0) {
                tinygltf::Texture &tex = model.textures[0];
                if (tex.source > -1) {
                    tinygltf::Image &image = model.images[tex.source];
                    glGenTextures(1, &texid);
                    glBindTexture(GL_TEXTURE_2D, texid);
                    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
                    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
                    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
                    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
                    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
                    GLenum format = (image.component == 3) ? GL_RGB : GL_RGBA;
                    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, image.width, image.height, 0, format, GL_UNSIGNED_BYTE, &image.image.at(0));
                }
            }

            PrimitiveObject primitiveObject;
            primitiveObject.vao = vao;
            primitiveObject.vbos = vbos;
            primitiveObject.textureID = texid; // FIXED: Saving texture ID
            primitiveObjects.push_back(primitiveObject);
            glBindVertexArray(0);
        }
    }

    void bindModelNodes(std::vector<PrimitiveObject> &primitiveObjects, tinygltf::Model &model, tinygltf::Node &node) {
        if ((node.mesh >= 0) && (node.mesh < model.meshes.size())) bindMesh(primitiveObjects, model, model.meshes[node.mesh]);
        for (size_t i = 0; i < node.children.size(); i++) bindModelNodes(primitiveObjects, model, model.nodes[node.children[i]]);
    }

    std::vector<PrimitiveObject> bindModel(tinygltf::Model &model) {
        std::vector<PrimitiveObject> primitiveObjects;
        const tinygltf::Scene &scene = model.scenes[model.defaultScene];
        for (size_t i = 0; i < scene.nodes.size(); ++i) bindModelNodes(primitiveObjects, model, model.nodes[scene.nodes[i]]);
        return primitiveObjects;
    }

    void drawMesh(const std::vector<PrimitiveObject> &primitiveObjects, tinygltf::Model &model, tinygltf::Mesh &mesh) {
        for (size_t i = 0; i < mesh.primitives.size(); ++i) {

            // FIXED: Bind the saved base texture to Texture Unit 0
            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D, primitiveObjects[i].textureID);
            glUniform1i(glGetUniformLocation(programID, "textureSampler"), 0);

            GLuint vao = primitiveObjects[i].vao;
            std::map<int, GLuint> vbos = primitiveObjects[i].vbos;
            glBindVertexArray(vao);
            tinygltf::Primitive primitive = mesh.primitives[i];
            tinygltf::Accessor indexAccessor = model.accessors[primitive.indices];
            glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, vbos.at(indexAccessor.bufferView));
            glDrawElements(primitive.mode, indexAccessor.count, indexAccessor.componentType, BUFFER_OFFSET(indexAccessor.byteOffset));
            glBindVertexArray(0);
        }
    }

    void drawModelNodes(const std::vector<PrimitiveObject>& primitiveObjects, tinygltf::Model &model, tinygltf::Node &node) {
        if ((node.mesh >= 0) && (node.mesh < model.meshes.size())) drawMesh(primitiveObjects, model, model.meshes[node.mesh]);
        for (size_t i = 0; i < node.children.size(); i++) drawModelNodes(primitiveObjects, model, model.nodes[node.children[i]]);
    }

    void render(glm::mat4 vpMatrix, glm::mat4 lightSpaceMatrix, GLuint shadowMapTexture) {
        glUseProgram(programID);

        glm::mat4 modelMatrix = glm::mat4(1.0f);
        modelMatrix = glm::rotate(modelMatrix, glm::radians(maskRotationY), glm::vec3(0.0f, 1.0f, 0.0f));
        glm::mat4 mvp = vpMatrix * modelMatrix;

        glUniformMatrix4fv(mvpMatrixID, 1, GL_FALSE, &mvp[0][0]);
        glUniformMatrix4fv(modelMatrixID, 1, GL_FALSE, &modelMatrix[0][0]);
        glUniformMatrix4fv(lightSpaceMatrixID, 1, GL_FALSE, &lightSpaceMatrix[0][0]);
        glUniform3fv(lightPositionID, 1, &lightPosition[0]);
        glUniform3fv(lightIntensityID, 1, &lightIntensity[0]);

        // Bind shadow map to Texture Unit 1
        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D, shadowMapTexture);
        glUniform1i(shadowMapID, 1);

        const tinygltf::Scene &scene = model.scenes[model.defaultScene];
        for (size_t i = 0; i < scene.nodes.size(); ++i) drawModelNodes(primitiveObjects, model, model.nodes[scene.nodes[i]]);
    }

    void cleanup() { glDeleteProgram(programID); }
};
struct Ground {
	GLfloat vertex_buffer_data[12] = {
		-20.0f, -1.5f, -20.0f,
		 20.0f, -1.5f, -20.0f,
		 20.0f, -1.5f,  20.0f,
		-20.0f, -1.5f,  20.0f
	};

	GLfloat color_buffer_data[12] = {
		0.4f, 0.4f, 0.4f,  0.4f, 0.4f, 0.4f,
		0.4f, 0.4f, 0.4f,  0.4f, 0.4f, 0.4f
	};

	GLfloat normal_buffer_data[12] = {
		0.0f, 1.0f, 0.0f,  0.0f, 1.0f, 0.0f,
		0.0f, 1.0f, 0.0f,  0.0f, 1.0f, 0.0f
	};

	GLuint index_buffer_data[6] = {
		0, 2, 1,
		0, 3, 2
	};

	GLuint vertexArrayID;
	GLuint vertexBufferID;
	GLuint indexBufferID;
	GLuint colorBufferID;
	GLuint normalBufferID;

	GLuint mvpMatrixID;
	GLuint modelMatrixID;
	GLuint lightSpaceMatrixID;
	GLuint shadowMapID;
	GLuint lightPositionID;
	GLuint lightIntensityID;
	GLuint programID;

	void initialize() {
		glGenVertexArrays(1, &vertexArrayID);
		glBindVertexArray(vertexArrayID);

		glGenBuffers(1, &vertexBufferID);
		glBindBuffer(GL_ARRAY_BUFFER, vertexBufferID);
		glBufferData(GL_ARRAY_BUFFER, sizeof(vertex_buffer_data), vertex_buffer_data, GL_STATIC_DRAW);

		glGenBuffers(1, &colorBufferID);
		glBindBuffer(GL_ARRAY_BUFFER, colorBufferID);
		glBufferData(GL_ARRAY_BUFFER, sizeof(color_buffer_data), color_buffer_data, GL_STATIC_DRAW);

		glGenBuffers(1, &normalBufferID);
		glBindBuffer(GL_ARRAY_BUFFER, normalBufferID);
		glBufferData(GL_ARRAY_BUFFER, sizeof(normal_buffer_data), normal_buffer_data, GL_STATIC_DRAW);

		glGenBuffers(1, &indexBufferID);
		glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, indexBufferID);
		glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(index_buffer_data), index_buffer_data, GL_STATIC_DRAW);

		programID = LoadShadersFromFile("../lab3/box.vert", "../lab3/box.frag");

		mvpMatrixID = glGetUniformLocation(programID, "MVP");
		modelMatrixID = glGetUniformLocation(programID, "Model");
		lightSpaceMatrixID = glGetUniformLocation(programID, "lightSpaceMatrix");
		shadowMapID = glGetUniformLocation(programID, "shadowMap");
		lightPositionID = glGetUniformLocation(programID, "lightPosition");
		lightIntensityID = glGetUniformLocation(programID, "lightIntensity");
	}

	void render(glm::mat4 vp, glm::mat4 lightSpace, GLuint depthMap) {
		glUseProgram(programID);

		glBindVertexArray(vertexArrayID);

		glEnableVertexAttribArray(0);
		glBindBuffer(GL_ARRAY_BUFFER, vertexBufferID);
		glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 0, 0);

		glEnableVertexAttribArray(1);
		glBindBuffer(GL_ARRAY_BUFFER, colorBufferID);
		glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 0, 0);

		glEnableVertexAttribArray(2);
		glBindBuffer(GL_ARRAY_BUFFER, normalBufferID);
		glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, 0, 0);

		glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, indexBufferID);

		glm::mat4 model = glm::mat4(1.0f);
		glm::mat4 mvp = vp * model;

		glUniformMatrix4fv(mvpMatrixID, 1, GL_FALSE, &mvp[0][0]);
		glUniformMatrix4fv(modelMatrixID, 1, GL_FALSE, &model[0][0]);
		glUniformMatrix4fv(lightSpaceMatrixID, 1, GL_FALSE, &lightSpace[0][0]);
		glUniform3fv(lightPositionID, 1, &lightPosition[0]);
		glUniform3fv(lightIntensityID, 1, &lightIntensity[0]);

		glActiveTexture(GL_TEXTURE0);
		glBindTexture(GL_TEXTURE_2D, depthMap);
		glUniform1i(shadowMapID, 0);

		glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);

		glDisableVertexAttribArray(0);
		glDisableVertexAttribArray(1);
		glDisableVertexAttribArray(2);

		glBindVertexArray(0);
	}

	void cleanup() {
		glDeleteBuffers(1, &vertexBufferID);
		glDeleteBuffers(1, &colorBufferID);
		glDeleteBuffers(1, &normalBufferID);
		glDeleteBuffers(1, &indexBufferID);
		glDeleteVertexArrays(1, &vertexArrayID);
		glDeleteProgram(programID);
	}
};

int main(void) {
    if (!glfwInit()) return -1;
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    window = glfwCreateWindow(windowWidth, windowHeight, "Lab 3 Part B", NULL, NULL);
    if (window == NULL) { glfwTerminate(); return -1; }
    glfwMakeContextCurrent(window);
    glfwSetKeyCallback(window, key_callback);
    glfwSetCursorPosCallback(window, cursor_callback);
    gladLoadGL(glfwGetProcAddress);
    shadowMapWidth = 2048;
    shadowMapHeight = 2048;

    glClearColor(0.2f, 0.2f, 0.25f, 0.0f);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);

    // Initialize custom model
    CustomModel myModel;
    myModel.initialize("../lab3/model/mask/mask.gltf");

    Ground myGround;
    myGround.initialize();

    // FBO Setup
    GLuint depthMapFBO, depthMap;
    glGenFramebuffers(1, &depthMapFBO);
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

    glm::mat4 projectionMatrix = glm::perspective(glm::radians(FoV), (float)windowWidth / windowHeight, zNear, zFar);

    do {
        // Pass 1: Shadow Map
        glm::mat4 lightProjection = glm::perspective(glm::radians(depthFoV), (float)shadowMapWidth / (float)shadowMapHeight, depthNear, depthFar);
        glm::mat4 lightView = glm::lookAt(lightPosition, lightPosition + glm::vec3(0.0f, -1.0f, 0.0f), lightUp);
        glm::mat4 lightSpaceMatrix = lightProjection * lightView;

        glViewport(0, 0, shadowMapWidth, shadowMapHeight);
        glBindFramebuffer(GL_FRAMEBUFFER, depthMapFBO);
        glClear(GL_DEPTH_BUFFER_BIT);

        myModel.render(lightSpaceMatrix, lightSpaceMatrix, depthMap);
        myGround.render(lightSpaceMatrix, lightSpaceMatrix, depthMap);
        glBindFramebuffer(GL_FRAMEBUFFER, 0);

        // Pass 2: Final Render
        glViewport(0, 0, windowWidth, windowHeight);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        glm::mat4 viewMatrix = glm::lookAt(eye_center, lookat, up);
        glm::mat4 vp = projectionMatrix * viewMatrix;

        myModel.render(vp, lightSpaceMatrix, depthMap);
        myGround.render(vp, lightSpaceMatrix, depthMap);

        glfwSwapBuffers(window);
        glfwPollEvents();

    } while (!glfwWindowShouldClose(window));

    myModel.cleanup();
    myGround.cleanup();
    glfwTerminate();
    return 0;
}

static void key_callback(GLFWwindow *window, int key, int scancode, int action, int mode)
{
	if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS)
		glfwSetWindowShouldClose(window, GL_TRUE);

	if (key == GLFW_KEY_W && (action == GLFW_REPEAT || action == GLFW_PRESS))
	{
		lightPosition.z -= 1.0f;
	}

	if (key == GLFW_KEY_S && (action == GLFW_REPEAT || action == GLFW_PRESS))
	{
		lightPosition.z += 1.0f;
	}

	if (key == GLFW_KEY_A && (action == GLFW_REPEAT || action == GLFW_PRESS))
	{
		maskRotationY -= 2.0f;
	}

	if (key == GLFW_KEY_D && (action == GLFW_REPEAT || action == GLFW_PRESS))
	{
		maskRotationY += 2.0f;
	}
}

static void cursor_callback(GLFWwindow *window, double xpos, double ypos)
{
	float x = (xpos / windowWidth) * 2.0f - 1.0f;
	float y = 1.0f - (ypos / windowHeight) * 2.0f;

	lightPosition.x = x * 20.0f;
}