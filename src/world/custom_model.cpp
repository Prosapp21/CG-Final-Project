#include "world/custom_model.h"

// Camera and lighting, defined in main.cpp
extern glm::vec3 eye_center;
extern glm::vec3 lightPosition;
extern glm::vec3 lightIntensity;

// ============================================================================
// CustomModel (Adapted from lab3_myscene.cpp for gbuffer.vert & gbuffer.frag)
// ============================================================================

    bool CustomModel::loadModel(tinygltf::Model &model, const char *filename) {
        tinygltf::TinyGLTF loader;
        std::string err, warn;

        bool res = loader.LoadASCIIFromFile(&model, &err, &warn, filename);

        if (!res) std::cout << "Failed to load glTF: " << filename << std::endl;
        else std::cout << "Loaded glTF: " << filename << std::endl;
        return res;
    }

    void CustomModel::initialize(const char* filepath) {
        if (!loadModel(model, filepath)) return;
        primitiveObjects = bindModel(model);

        programID = LoadShadersFromFile("../src/shaders/gbuffer.vert", "../src/shaders/gbuffer.frag");
        mvpMatrixID = glGetUniformLocation(programID, "MVP");
        modelMatrixID = glGetUniformLocation(programID, "Model");
        lightPositionID = glGetUniformLocation(programID, "lightPosition");
        lightIntensityID = glGetUniformLocation(programID, "lightIntensity");
        cameraPosID = glGetUniformLocation(programID, "cameraPos");
        useTextureID = glGetUniformLocation(programID, "useTexture");
        baseColorID = glGetUniformLocation(programID, "baseColor");
        emissiveColorID = glGetUniformLocation(programID, "emissiveColor");
        materialReflectivityID = glGetUniformLocation(programID, "materialReflectivity");
    }

    void CustomModel::bindMesh(std::vector<PrimitiveObject> &primitiveObjects, tinygltf::Model &model, tinygltf::Mesh &mesh) {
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

    void CustomModel::bindModelNodes(std::vector<PrimitiveObject> &primitiveObjects, tinygltf::Model &model, tinygltf::Node &node) {
        if ((node.mesh >= 0) && (node.mesh < model.meshes.size())) bindMesh(primitiveObjects, model, model.meshes[node.mesh]);
        for (size_t i = 0; i < node.children.size(); i++) bindModelNodes(primitiveObjects, model, model.nodes[node.children[i]]);
    }

    std::vector<CustomModel::PrimitiveObject> CustomModel::bindModel(tinygltf::Model &model) {
        std::vector<PrimitiveObject> primitiveObjects;
        const tinygltf::Scene &scene = model.scenes[model.defaultScene];
        for (size_t i = 0; i < scene.nodes.size(); ++i) bindModelNodes(primitiveObjects, model, model.nodes[scene.nodes[i]]);
        return primitiveObjects;
    }

    void CustomModel::drawMesh(const std::vector<PrimitiveObject> &primitiveObjects, tinygltf::Model &model, tinygltf::Mesh &mesh, int meshIndex) {
        for (size_t i = 0; i < mesh.primitives.size(); ++i) {
            tinygltf::Primitive primitive = mesh.primitives[i];
            tinygltf::Material &material = model.materials[primitive.material];

            // Skip the glass of the lantern, otherwise it covers the flame
            if (material.alphaMode.compare("BLEND") == 0) continue;

            // The lantern has 7 meshes with one primitive each, so the mesh index gives the primitive object
            const PrimitiveObject &primitiveObject = primitiveObjects[meshIndex + i];

            // Set the color of this part of the lantern. The two parts of the flame also glow by themselves
            const std::vector<double> &color = material.pbrMetallicRoughness.baseColorFactor;
            glm::vec3 emissiveColor(0.0f);
            if (material.name.compare("mat12") == 0) emissiveColor = glm::vec3(14.0f, 7.0f, 2.0f);
            if (material.name.compare("mat13") == 0) emissiveColor = glm::vec3(5.0f, 1.4f, 0.15f);
            glUniform3f(baseColorID, color[0], color[1], color[2]);
            glUniform3fv(emissiveColorID, 1, &emissiveColor[0]);
            glUniform1i(useTextureID, primitiveObject.textureID != 0);

            // FIXED: Bind the saved base texture to Texture Unit 0
            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D, primitiveObject.textureID);
            glUniform1i(glGetUniformLocation(programID, "textureSampler"), 0);

            GLuint vao = primitiveObject.vao;
            std::map<int, GLuint> vbos = primitiveObject.vbos;
            glBindVertexArray(vao);
            tinygltf::Accessor indexAccessor = model.accessors[primitive.indices];
            glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, vbos.at(indexAccessor.bufferView));
            glDrawElements(primitive.mode, indexAccessor.count, indexAccessor.componentType, BUFFER_OFFSET(indexAccessor.byteOffset));
            glBindVertexArray(0);
        }
    }

    void CustomModel::drawModelNodes(const std::vector<PrimitiveObject>& primitiveObjects, tinygltf::Model &model, tinygltf::Node &node) {
        if ((node.mesh >= 0) && (node.mesh < model.meshes.size())) drawMesh(primitiveObjects, model, model.meshes[node.mesh], node.mesh);
        for (size_t i = 0; i < node.children.size(); i++) drawModelNodes(primitiveObjects, model, model.nodes[node.children[i]]);
    }

    glm::mat4 CustomModel::getModelMatrix() const {
        // Compute Model Matrix: Translation -> Rotation -> Scale
        glm::mat4 modelMatrix = glm::mat4(1.0f);
        modelMatrix = glm::translate(modelMatrix, position);
        modelMatrix = glm::rotate(modelMatrix, glm::radians(rotationY), glm::vec3(0.0f, 1.0f, 0.0f));
        modelMatrix = glm::scale(modelMatrix, scale);
        return modelMatrix;
    }

    glm::vec3 CustomModel::getFlameWorldPosition() const {
        return glm::vec3(getModelMatrix() * glm::vec4(flamePosition, 1.0f));
    }

    void CustomModel::render(glm::mat4 vpMatrix) {
        if (primitiveObjects.empty()) return;
        glUseProgram(programID);

        glm::mat4 modelMatrix = getModelMatrix();
        glm::mat4 mvp = vpMatrix * modelMatrix;

        glUniformMatrix4fv(mvpMatrixID, 1, GL_FALSE, &mvp[0][0]);
        glUniformMatrix4fv(modelMatrixID, 1, GL_FALSE, &modelMatrix[0][0]);
        glUniform3fv(lightPositionID, 1, &lightPosition[0]);
        glUniform3fv(lightIntensityID, 1, &lightIntensity[0]);

        // Set the other G-Buffer data
        glUniform3fv(cameraPosID, 1, &eye_center[0]);
        glUniform1f(materialReflectivityID, 0.0f);

        const tinygltf::Scene &scene = model.scenes[model.defaultScene];
        for (size_t i = 0; i < scene.nodes.size(); ++i) drawModelNodes(primitiveObjects, model, model.nodes[scene.nodes[i]]);
    }

    void CustomModel::cleanup() { glDeleteProgram(programID); }
