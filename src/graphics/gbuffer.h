#ifndef GBUFFER_H
#define GBUFFER_H

#include <glad/gl.h>
#include <glm/glm.hpp>
#include <vector>
#include <string>

struct RenderPipeline {
	int width = 1024;
	int height = 768;

	// 1. Geometry Pass FBO & 4 Multiple Render Targets (matches gbuffer.frag locations 0..3)
	GLuint gBufferFBO = 0;
	GLuint gPosition = 0;    // GL_COLOR_ATTACHMENT0: RGB = World Position, A = Camera Distance
	GLuint gNormalMat = 0;   // GL_COLOR_ATTACHMENT1: RGB = World Normal,   A = Reflectivity
	GLuint gDirectHDR = 0;   // GL_COLOR_ATTACHMENT2: RGB = Linear HDR Candle Radiance + Emissive
	GLuint gAlbedo = 0;      // GL_COLOR_ATTACHMENT3: RGB = Surface Albedo
	GLuint gDepth = 0;       // GL_DEPTH_ATTACHMENT

	// 2. Screen-Space Ambient Occlusion (SSAO) FBOs & Noise
	GLuint ssaoFBO = 0;
	GLuint ssaoBlurFBO = 0;
	GLuint ssaoColorTex = 0;
	GLuint ssaoBlurTex = 0;
	GLuint ssaoNoiseTex = 0;
	std::vector<glm::vec3> ssaoKernel;

	// 3. Hybrid Ray-Tracing Output Texture (uploaded from CPU threads in Q3)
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

	// Full-screen quad buffers (copied verbatim in Lab 3 VAO/VBO/EBO style)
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
	void renderBloom();
	void saveDepthTexture(GLuint fbo, std::string filename);
	void saveScreenshot(GLuint fbo, int captureWidth, int captureHeight, std::string filename);
	void cleanup();
};

#endif // GBUFFER_H