#include "world/custom_model.h"

#include <algorithm>
#include <cctype>

namespace {
    std::string toLowerCopy(const std::string &str) {
        std::string out = str;
        std::transform(out.begin(), out.end(), out.begin(),
            [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        return out;
    }

    bool containsKeyword(const std::string &haystack, const std::vector<std::string> &keywords) {
        std::string lower = toLowerCopy(haystack);
        for (size_t i = 0; i < keywords.size(); ++i) {
            if (lower.find(keywords[i]) != std::string::npos) {
                return true;
            }
        }
        return false;
    }
}

    bool CustomModel::loadModel(tinygltf::Model &model, const char *filename) {
        tinygltf::TinyGLTF loader;
        std::string err, warn;

        std::string pathStr(filename);
        std::string lowerPath = toLowerCopy(pathStr);
        bool isBinary = (lowerPath.size() >= 4 && lowerPath.substr(lowerPath.size() - 4) == ".glb");

        bool res = isBinary
            ? loader.LoadBinaryFromFile(&model, &err, &warn, filename)
            : loader.LoadASCIIFromFile(&model, &err, &warn, filename);

        if (!warn.empty()) std::cout << "WARN: " << warn << std::endl;
        if (!err.empty()) std::cout << "ERR: " << err << std::endl;
        if (!res) std::cout << "Failed to load glTF: " << filename << std::endl;
        else std::cout << "Loaded glTF: " << filename << std::endl;
        return res;
    }

    bool CustomModel::initialize(const char* filepath, GLuint gBufferProgramID) {
        if (!loadModel(model, filepath)) return false;

        primitiveObjects.clear();
        meshPrimitiveOffsets.clear();
        primitiveObjects = bindModel(model);

        programID = gBufferProgramID;
        mvpMatrixID = glGetUniformLocation(programID, "MVP");
        modelMatrixID = glGetUniformLocation(programID, "Model");
        textureSamplerID = glGetUniformLocation(programID, "textureSampler");
        useTextureID = glGetUniformLocation(programID, "useTexture");
        baseColorID = glGetUniformLocation(programID, "baseColor");
        emissiveColorID = glGetUniformLocation(programID, "emissiveColor");
        materialReflectivityID = glGetUniformLocation(programID, "materialReflectivity");

        return true;
    }

    glm::mat4 CustomModel::getNodeTransform(const tinygltf::Node &node) const {
        glm::mat4 transform(1.0f);

        if (node.matrix.size() == 16) {
            transform = glm::make_mat4(node.matrix.data());
        } else {
            if (node.translation.size() == 3) {
                transform = glm::translate(transform, glm::vec3(node.translation[0], node.translation[1], node.translation[2]));
            }
            if (node.rotation.size() == 4) {
                glm::quat q(
                    static_cast<float>(node.rotation[3]),
                    static_cast<float>(node.rotation[0]),
                    static_cast<float>(node.rotation[1]),
                    static_cast<float>(node.rotation[2])
                );
                transform *= glm::mat4_cast(q);
            }
            if (node.scale.size() == 3) {
                transform = glm::scale(transform, glm::vec3(node.scale[0], node.scale[1], node.scale[2]));
            }
        }
        return transform;
    }

    void CustomModel::bindMesh(std::vector<PrimitiveObject> &primitiveObjects, tinygltf::Model &model, tinygltf::Mesh &mesh, int meshIndex) {
        if (meshPrimitiveOffsets.find(meshIndex) != meshPrimitiveOffsets.end()) {
            return; // Already bound if referenced by multiple nodes
        }
        meshPrimitiveOffsets[meshIndex] = primitiveObjects.size();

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

            glm::vec3 localCenter(0.0f);

            for (auto &attrib : primitive.attributes) {
                tinygltf::Accessor accessor = model.accessors[attrib.second];
                int byteStride = accessor.ByteStride(model.bufferViews[accessor.bufferView]);
                glBindBuffer(GL_ARRAY_BUFFER, vbos[accessor.bufferView]);

                int size = (accessor.type != TINYGLTF_TYPE_SCALAR) ? accessor.type : 1;
                int vaa = -1;
                
                if (attrib.first.compare("POSITION") == 0) {
                    vaa = 0;
                    if (accessor.minValues.size() == 3 && accessor.maxValues.size() == 3) {
                        localCenter = glm::vec3(
                            0.5f * (accessor.minValues[0] + accessor.maxValues[0]),
                            0.5f * (accessor.minValues[1] + accessor.maxValues[1]),
                            0.5f * (accessor.minValues[2] + accessor.maxValues[2])
                        );
                    }
                }
                if (attrib.first.compare("TEXCOORD_0") == 0) vaa = 1;
                if (attrib.first.compare("NORMAL") == 0) vaa = 2; // FIXED: Now loading normals

                if (vaa > -1) {
                    glEnableVertexAttribArray(vaa);
                    glVertexAttribPointer(vaa, size, accessor.componentType, accessor.normalized ? GL_TRUE : GL_FALSE, byteStride, BUFFER_OFFSET(accessor.byteOffset));
                }
            }

            // Read glTF PBR material (baseColorFactor, baseColorTexture, emissiveFactor, alphaMode)
            GLuint texid = 0;
            bool hasTex = false;
            glm::vec3 baseCol(1.0f);
            float alpha = 1.0f;
            glm::vec3 emissiveCol(0.0f);
            bool isFlame = false;
            bool isGlass = false;

            std::string matName = "";
            if (primitive.material >= 0 && primitive.material < (int)model.materials.size()) {
                const tinygltf::Material &mat = model.materials[primitive.material];
                matName = mat.name;

                // Extract PBR baseColorFactor (used heavily by Poly Pizza low-poly models)
                if (mat.pbrMetallicRoughness.baseColorFactor.size() == 4) {
                    baseCol = glm::vec3(
                        static_cast<float>(mat.pbrMetallicRoughness.baseColorFactor[0]),
                        static_cast<float>(mat.pbrMetallicRoughness.baseColorFactor[1]),
                        static_cast<float>(mat.pbrMetallicRoughness.baseColorFactor[2])
                    );
                    alpha = static_cast<float>(mat.pbrMetallicRoughness.baseColorFactor[3]);
                }

                // Extract texture if assigned to this primitive's material
                int texIndex = mat.pbrMetallicRoughness.baseColorTexture.index;
                if (texIndex >= 0 && texIndex < (int)model.textures.size()) {
                    tinygltf::Texture &tex = model.textures[texIndex];
                    if (tex.source > -1 && tex.source < (int)model.images.size()) {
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
                        hasTex = true;
                    }
                }

                // Check glTF emissiveFactor first
                if (mat.emissiveFactor.size() == 3) {
                    glm::vec3 ef(
                        static_cast<float>(mat.emissiveFactor[0]),
                        static_cast<float>(mat.emissiveFactor[1]),
                        static_cast<float>(mat.emissiveFactor[2])
                    );
                    if (glm::length(ef) > 0.01f) {
                        emissiveCol = ef * 14.0f;
                        isFlame = true;
                    }
                }

                // Detect translucent glass globe
                if (mat.alphaMode == "BLEND" || alpha < 0.95f || containsKeyword(matName, {"glass", "globe", "transparent"})) {
                    isGlass = true;
                }
            } else if (model.textures.size() > 0) {
                // Fallback to Lab 3's default texture[0] behavior for single-texture TRELLIS glTFs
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
                    hasTex = true;
                }
            }

            // Auto-detect flame mesh/material by name or warm yellow-gold color so it glows in Bloom
            bool namedFlame = containsKeyword(mesh.name, {"flame", "fire", "candle", "wick", "glow"}) ||
                              containsKeyword(matName, {"flame", "fire", "candle", "wick", "glow"});
            bool warmYellowFlameColor = (!hasTex && !isGlass && baseCol.r > 0.72f && baseCol.g > 0.50f && baseCol.b < 0.45f);

            if (!isFlame && (namedFlame || warmYellowFlameColor)) {
                isFlame = true;
                emissiveCol = flameEmissiveColor;
                flameLocalOffset = localCenter;
            }

            PrimitiveObject primitiveObject;
            primitiveObject.vao = vao;
            primitiveObject.vbos = vbos;
            primitiveObject.textureID = texid; // FIXED: Saving texture ID
            primitiveObject.hasTexture = hasTex;
            primitiveObject.baseColorFactor = baseCol;
            primitiveObject.alpha = alpha;
            primitiveObject.emissiveColor = emissiveCol;
            primitiveObject.isFlame = isFlame;
            primitiveObject.isGlass = isGlass;
            primitiveObject.localCenter = localCenter;
            primitiveObjects.push_back(primitiveObject);
            glBindVertexArray(0);
        }
    }

    void CustomModel::bindModelNodes(std::vector<PrimitiveObject> &primitiveObjects, tinygltf::Model &model, tinygltf::Node &node) {
        if ((node.mesh >= 0) && (node.mesh < (int)model.meshes.size())) bindMesh(primitiveObjects, model, model.meshes[node.mesh], node.mesh);
        for (size_t i = 0; i < node.children.size(); i++) bindModelNodes(primitiveObjects, model, model.nodes[node.children[i]]);
    }

    std::vector<CustomModel::PrimitiveObject> CustomModel::bindModel(tinygltf::Model &model) {
        std::vector<PrimitiveObject> primitiveObjects;
        const tinygltf::Scene &scene = model.scenes[model.defaultScene];
        for (size_t i = 0; i < scene.nodes.size(); ++i) bindModelNodes(primitiveObjects, model, model.nodes[scene.nodes[i]]);
        return primitiveObjects;
    }

    void CustomModel::drawMesh(const std::vector<PrimitiveObject> &primitiveObjects, tinygltf::Model &model, tinygltf::Mesh &mesh, int meshIndex, glm::mat4 vpMatrix, glm::mat4 modelMatrix, bool glassPass) {
        size_t baseOffset = meshPrimitiveOffsets[meshIndex];

        glm::mat4 mvp = vpMatrix * modelMatrix;
        glUniformMatrix4fv(mvpMatrixID, 1, GL_FALSE, &mvp[0][0]);
        glUniformMatrix4fv(modelMatrixID, 1, GL_FALSE, &modelMatrix[0][0]);

        for (size_t i = 0; i < mesh.primitives.size(); ++i) {
            const PrimitiveObject &primObj = primitiveObjects[baseOffset + i];

            // Keep translucent glass out of the opaque G-Buffer pass so the inner flame isn't occluded
            if (primObj.isGlass != glassPass) {
                continue;
            }

            // Bind per-primitive texture & PBR baseColorFactor + emissiveColor
            glUniform1i(useTextureID, primObj.hasTexture ? 1 : 0);
            glUniform3fv(baseColorID, 1, &primObj.baseColorFactor[0]);
            glUniform3fv(emissiveColorID, 1, &primObj.emissiveColor[0]);
            glUniform1f(materialReflectivityID, reflectivity);

            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D, primObj.hasTexture ? primObj.textureID : 0);
            glUniform1i(textureSamplerID, 0);

            GLuint vao = primObj.vao;
            const std::map<int, GLuint> &vbos = primObj.vbos;
            glBindVertexArray(vao);
            tinygltf::Primitive primitive = mesh.primitives[i];
            tinygltf::Accessor indexAccessor = model.accessors[primitive.indices];
            glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, vbos.at(indexAccessor.bufferView));
            glDrawElements(primitive.mode, indexAccessor.count, indexAccessor.componentType, BUFFER_OFFSET(indexAccessor.byteOffset));
            glBindVertexArray(0);
        }
    }

    void CustomModel::drawModelNodes(const std::vector<PrimitiveObject>& primitiveObjects, tinygltf::Model &model, tinygltf::Node &node, glm::mat4 vpMatrix, glm::mat4 parentMatrix, bool glassPass) {
        glm::mat4 currentMatrix = parentMatrix * getNodeTransform(node);
        if ((node.mesh >= 0) && (node.mesh < (int)model.meshes.size())) drawMesh(primitiveObjects, model, model.meshes[node.mesh], node.mesh, vpMatrix, currentMatrix, glassPass);
        for (size_t i = 0; i < node.children.size(); i++) drawModelNodes(primitiveObjects, model, model.nodes[node.children[i]], vpMatrix, currentMatrix, glassPass);
    }

    glm::mat4 CustomModel::computeHandAttachedMatrix(const glm::mat4 &handWorldTransform) const {
        // Use only the position of the hand, so the lantern hangs upright however the hand is turned
        glm::vec3 handPos = glm::vec3(handWorldTransform[3]);
        glm::mat4 modelMatrix = glm::translate(glm::mat4(1.0f), handPos);
        modelMatrix = glm::rotate(modelMatrix, glm::radians(handRotationDeg.y), glm::vec3(0.0f, 1.0f, 0.0f));
        modelMatrix = glm::rotate(modelMatrix, glm::radians(handRotationDeg.x), glm::vec3(1.0f, 0.0f, 0.0f));
        modelMatrix = glm::rotate(modelMatrix, glm::radians(handRotationDeg.z), glm::vec3(0.0f, 0.0f, 1.0f));
        // The offset comes after the rotations, so the lantern turns around the ring in the hand
        modelMatrix = glm::translate(modelMatrix, handOffset);
        modelMatrix = glm::scale(modelMatrix, scale);
        return modelMatrix;
    }

    glm::vec3 CustomModel::getFlameWorldPosition(const glm::mat4 &propModelMatrix) const {
        return glm::vec3(propModelMatrix * glm::vec4(flameLocalOffset, 1.0f));
    }

    void CustomModel::setPrimitiveEmissive(int primitiveIndex, glm::vec3 emissive) {
        if (primitiveIndex >= 0 && primitiveIndex < (int)primitiveObjects.size()) {
            primitiveObjects[primitiveIndex].emissiveColor = emissive;
            primitiveObjects[primitiveIndex].isFlame = (glm::length(emissive) > 0.01f);
            flameLocalOffset = primitiveObjects[primitiveIndex].localCenter;
        }
    }

    void CustomModel::render(glm::mat4 vpMatrix, glm::mat4 customModelMatrix) {
        if (primitiveObjects.empty()) return;
        glUseProgram(programID);

        const tinygltf::Scene &scene = model.scenes[model.defaultScene];
        for (size_t i = 0; i < scene.nodes.size(); ++i) {
            drawModelNodes(primitiveObjects, model, model.nodes[scene.nodes[i]], vpMatrix, customModelMatrix, false);
        }
    }

    void CustomModel::render(glm::mat4 vpMatrix) {
        glm::mat4 modelMatrix = glm::mat4(1.0f);
        modelMatrix = glm::translate(modelMatrix, position);
        modelMatrix = glm::rotate(modelMatrix, glm::radians(rotationDeg.y), glm::vec3(0.0f, 1.0f, 0.0f));
        modelMatrix = glm::rotate(modelMatrix, glm::radians(rotationDeg.x), glm::vec3(1.0f, 0.0f, 0.0f));
        modelMatrix = glm::rotate(modelMatrix, glm::radians(rotationDeg.z), glm::vec3(0.0f, 0.0f, 1.0f));
        modelMatrix = glm::scale(modelMatrix, scale);
        render(vpMatrix, modelMatrix);
    }

    void CustomModel::renderGlass(glm::mat4 vpMatrix, glm::mat4 customModelMatrix) {
        if (primitiveObjects.empty()) return;
        glUseProgram(programID);

        const tinygltf::Scene &scene = model.scenes[model.defaultScene];
        for (size_t i = 0; i < scene.nodes.size(); ++i) {
            drawModelNodes(primitiveObjects, model, model.nodes[scene.nodes[i]], vpMatrix, customModelMatrix, true);
        }
    }

    void CustomModel::cleanup() {
        for (size_t i = 0; i < primitiveObjects.size(); ++i) {
            glDeleteVertexArrays(1, &primitiveObjects[i].vao);
            if (primitiveObjects[i].hasTexture && primitiveObjects[i].textureID != 0) {
                glDeleteTextures(1, &primitiveObjects[i].textureID);
            }
        }
        primitiveObjects.clear();
        meshPrimitiveOffsets.clear();
    }