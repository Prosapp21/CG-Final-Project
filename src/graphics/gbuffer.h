#ifndef GBUFFER_H
#define GBUFFER_H

#include <glad/gl.h>
#include <glm/glm.hpp>
#include <vector>
#include <string>

struct RenderPipeline {
	int width = 1024;
	int height = 768;

	// 1. Geometry Pass FBO & 4 Multiple Render Targets 
	GLuint gBufferFBO = 0;
	GLuint gPosition = 0;    // GL_COLOR_ATTACHMENT0: RGB = World Position, A = Camera Distance
	GLuint gNormalMat = 0;   // GL_COLOR_ATTACHMENT1: RGB = World Normal,   A = Reflectivity
	GLuint gDirectHDR = 0;   // GL_COLOR_ATTACHMENT2: RGB = Linear HDR Candle Radiance + Emissive
	GLuint gAlbedo = 0;      // GL_COLOR_ATTACHMENT3: RGB = Surface Albedo
	GLuint gDepth = 0;       // GL_DEPTH_ATTACHMENT

	// 2. Two images for the Screen-Space Ambient Occlusion
	GLuint ssaoFBO[2] = { 0, 0 };
	GLuint ssaoTex[2] = { 0, 0 };
	GLuint ssaoProgramID = 0;
	GLuint ssaoBlurProgramID = 0;

	// 3. Hybrid Ray-Tracing Output Texture
	GLuint rayTracedTex = 0;
	int rtWidth = 0;
	int rtHeight = 0;

	// 4. The image before the tone mapping, and two small images for the bloom
	GLuint compositeFBO = 0;
	GLuint compositeHDRTex = 0;

	GLuint bloomFBO[2] = { 0, 0 };
	GLuint bloomTex[2] = { 0, 0 };
	GLuint brightProgramID = 0;
	GLuint blurProgramID = 0;

	// Full-screen quad buffers
	GLfloat quad_vertex_buffer_data[12] = {
		-1.0f, -1.0f, 0.0f,
		 1.0f, -1.0f, 0.0f,
		 1.0f,  1.0f, 0.0f,
		-1.0f,  1.0f, 0.0f
	};

	GLfloat quad_uv_buffer_data[8] = {
		0.0f, 0.0f,
		1.0f, 0.0f,
		1.0f, 1.0f,
		0.0f, 1.0f
	};

	GLuint quad_index_buffer_data[6] = {
		0, 1, 2,
		0, 2, 3
	};

	GLuint quadVertexArrayID = 0;
	GLuint quadVertexBufferID = 0;
	GLuint quadUVBufferID = 0;
	GLuint quadIndexBufferID = 0;

	bool initialize(int fbWidth, int fbHeight, int rtDownsample = 2);
	void bindGeometryPass();
	void readGBufferForRayTracing(std::vector<glm::vec4> &outPos, std::vector<glm::vec4> &outNormMat);
	void uploadRayTracedBuffer(const std::vector<glm::vec4> &rtPixels);
	void renderQuad();
	void renderSSAO(glm::mat4 projectionMatrix);
	void renderBloom();
	void saveDepthTexture(GLuint fbo, std::string filename);
	void saveScreenshot(GLuint fbo, int captureWidth, int captureHeight, std::string filename);
	void cleanup();
};

#endif // GBUFFER_H