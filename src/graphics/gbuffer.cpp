#include "graphics/gbuffer.h"

#include <render/shader.h>
#include <stb_image_write.h>
#include <iostream>
#include <random>
#include <cstring>

bool RenderPipeline::initialize(int fbWidth, int fbHeight, int rtDownsample) {
	width = fbWidth;
	height = fbHeight;

	// Full-screen Quad Buffers

	// Create a vertex array object
	glGenVertexArrays(1, &quadVertexArrayID);
	glBindVertexArray(quadVertexArrayID);

	// Create a vertex buffer object to store the vertex data
	glGenBuffers(1, &quadVertexBufferID);
	glBindBuffer(GL_ARRAY_BUFFER, quadVertexBufferID);
	glBufferData(GL_ARRAY_BUFFER, sizeof(quad_vertex_buffer_data), quad_vertex_buffer_data, GL_STATIC_DRAW);

	// Create a vertex buffer object to store the UV coordinates
	glGenBuffers(1, &quadUVBufferID);
	glBindBuffer(GL_ARRAY_BUFFER, quadUVBufferID);
	glBufferData(GL_ARRAY_BUFFER, sizeof(quad_uv_buffer_data), quad_uv_buffer_data, GL_STATIC_DRAW);

	// Create an index buffer object to store the index data that defines triangle faces
	glGenBuffers(1, &quadIndexBufferID);
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, quadIndexBufferID);
	glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(quad_index_buffer_data), quad_index_buffer_data, GL_STATIC_DRAW);



	// Prepare G-Buffer FBO & Multiple Render Targets

	glGenFramebuffers(1, &gBufferFBO);
	glBindFramebuffer(GL_FRAMEBUFFER, gBufferFBO);

	// Attachment 0: gPosition (xyz = worldPosition, w = camDist)
	glGenTextures(1, &gPosition);
	glBindTexture(GL_TEXTURE_2D, gPosition);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA32F, width, height, 0, GL_RGBA, GL_FLOAT, NULL);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
	glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, gPosition, 0);

	// Attachment 1: gNormalMat (xyz = worldNormal, w = materialReflectivity)
	glGenTextures(1, &gNormalMat);
	glBindTexture(GL_TEXTURE_2D, gNormalMat);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, width, height, 0, GL_RGBA, GL_FLOAT, NULL);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
	glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT1, GL_TEXTURE_2D, gNormalMat, 0);

	// Attachment 2: gDirectHDR (rgb = linear HDR radiance + emissive)
	glGenTextures(1, &gDirectHDR);
	glBindTexture(GL_TEXTURE_2D, gDirectHDR);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, width, height, 0, GL_RGBA, GL_FLOAT, NULL);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
	glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT2, GL_TEXTURE_2D, gDirectHDR, 0);

	// Attachment 3: gAlbedo (rgb = surface albedo)
	glGenTextures(1, &gAlbedo);
	glBindTexture(GL_TEXTURE_2D, gAlbedo);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
	glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT3, GL_TEXTURE_2D, gAlbedo, 0);

	GLenum attachments[4] = {
		GL_COLOR_ATTACHMENT0,
		GL_COLOR_ATTACHMENT1,
		GL_COLOR_ATTACHMENT2,
		GL_COLOR_ATTACHMENT3
	};
	glDrawBuffers(4, attachments);

	// Depth texture attachment (verbatim from lab3_cornellbox.cpp)
	glGenTextures(1, &gDepth);
	glBindTexture(GL_TEXTURE_2D, gDepth);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT, width, height, 0, GL_DEPTH_COMPONENT, GL_FLOAT, NULL);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
	glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, gDepth, 0);

	if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
		std::cerr << "ERROR: G-Buffer Framebuffer is not complete!" << std::endl;
		glBindFramebuffer(GL_FRAMEBUFFER, 0);
		return false;
	}




	// Prepare SSAO & Bilateral Blur FBOs
	glGenFramebuffers(1, &ssaoFBO);
	glBindFramebuffer(GL_FRAMEBUFFER, ssaoFBO);

	glGenTextures(1, &ssaoColorTex);
	glBindTexture(GL_TEXTURE_2D, ssaoColorTex);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_R16F, width, height, 0, GL_RED, GL_FLOAT, NULL);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
	glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, ssaoColorTex, 0);

	if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
		std::cerr << "ERROR: SSAO Framebuffer is not complete!" << std::endl;
		glBindFramebuffer(GL_FRAMEBUFFER, 0);
		return false;
	}

	glGenFramebuffers(1, &ssaoBlurFBO);
	glBindFramebuffer(GL_FRAMEBUFFER, ssaoBlurFBO);

	glGenTextures(1, &ssaoBlurTex);
	glBindTexture(GL_TEXTURE_2D, ssaoBlurTex);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_R16F, width, height, 0, GL_RED, GL_FLOAT, NULL);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
	glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, ssaoBlurTex, 0);

	if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
		std::cerr << "ERROR: SSAO Blur Framebuffer is not complete!" << std::endl;
		glBindFramebuffer(GL_FRAMEBUFFER, 0);
		return false;
	}

	// Deterministic 64-sample hemisphere kernel + 4x4 noise texture
	std::mt19937 rng(44052);
	std::uniform_real_distribution<float> dist01(0.0f, 1.0f);

	ssaoKernel.clear();
	for (int i = 0; i < 64; ++i) {
		glm::vec3 sample(
			dist01(rng) * 2.0f - 1.0f,
			dist01(rng) * 2.0f - 1.0f,
			dist01(rng)
		);
		sample = glm::normalize(sample);
		sample *= dist01(rng);

		float scale = static_cast<float>(i) / 64.0f;
		scale = 0.1f + scale * scale * 0.9f;
		sample *= scale;
		ssaoKernel.push_back(sample);
	}

	std::vector<glm::vec3> ssaoNoise;
	for (int i = 0; i < 16; ++i) {
		glm::vec3 noise(
			dist01(rng) * 2.0f - 1.0f,
			dist01(rng) * 2.0f - 1.0f,
			0.0f
		);
		ssaoNoise.push_back(noise);
	}

	glGenTextures(1, &ssaoNoiseTex);
	glBindTexture(GL_TEXTURE_2D, ssaoNoiseTex);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB16F, 4, 4, 0, GL_RGB, GL_FLOAT, ssaoNoise.data());
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);




	// The image before the tone mapping
	glGenFramebuffers(1, &compositeFBO);
	glBindFramebuffer(GL_FRAMEBUFFER, compositeFBO);

	glGenTextures(1, &compositeHDRTex);
	glBindTexture(GL_TEXTURE_2D, compositeHDRTex);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, width, height, 0, GL_RGBA, GL_FLOAT, NULL);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
	glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, compositeHDRTex, 0);

	if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
		std::cerr << "ERROR: Composite HDR Framebuffer is not complete!" << std::endl;
		glBindFramebuffer(GL_FRAMEBUFFER, 0);
		return false;
	}

	// Two images with half the size for the bloom
	glGenFramebuffers(2, bloomFBO);
	glGenTextures(2, bloomTex);
	for (int i = 0; i < 2; ++i) {
		glBindFramebuffer(GL_FRAMEBUFFER, bloomFBO[i]);
		glBindTexture(GL_TEXTURE_2D, bloomTex[i]);
		glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, width / 2, height / 2, 0, GL_RGBA, GL_FLOAT, NULL);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER); // Black outside of the image
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);
		glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, bloomTex[i], 0);

		if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
			std::cerr << "ERROR: Bloom Framebuffer is not complete!" << std::endl;
			glBindFramebuffer(GL_FRAMEBUFFER, 0);
			return false;
		}
	}

	// Create and compile our GLSL programs from the shaders
	brightProgramID = LoadShadersFromFile("../src/shaders/quad.vert", "../src/shaders/bloom_bright.frag");
	blurProgramID = LoadShadersFromFile("../src/shaders/quad.vert", "../src/shaders/bloom_blur.frag");

	// Ray-Tracing Output Texture
	rtWidth = width / rtDownsample;
	rtHeight = height / rtDownsample;
	std::vector<glm::vec4> defaultRT(rtWidth * rtHeight, glm::vec4(0.0f, 0.0f, 0.0f, 1.0f));

	glGenTextures(1, &rayTracedTex);
	glBindTexture(GL_TEXTURE_2D, rayTracedTex);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, rtWidth, rtHeight, 0, GL_RGBA, GL_FLOAT, defaultRT.data());
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

	glBindFramebuffer(GL_FRAMEBUFFER, 0);
	return true;
}

void RenderPipeline::bindGeometryPass() {
	glViewport(0, 0, width, height);
	glBindFramebuffer(GL_FRAMEBUFFER, gBufferFBO);

	GLenum attachments[4] = {
		GL_COLOR_ATTACHMENT0,
		GL_COLOR_ATTACHMENT1,
		GL_COLOR_ATTACHMENT2,
		GL_COLOR_ATTACHMENT3
	};
	glDrawBuffers(4, attachments);

	glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
}

void RenderPipeline::readGBufferForRayTracing(std::vector<glm::vec4> &outPos, std::vector<glm::vec4> &outNormMat) {
	static std::vector<glm::vec4> fullPos(width * height);
	static std::vector<glm::vec4> fullNorm(width * height);

	glBindFramebuffer(GL_FRAMEBUFFER, gBufferFBO);
	glReadBuffer(GL_COLOR_ATTACHMENT0);
	glReadPixels(0, 0, width, height, GL_RGBA, GL_FLOAT, fullPos.data());

	glReadBuffer(GL_COLOR_ATTACHMENT1);
	glReadPixels(0, 0, width, height, GL_RGBA, GL_FLOAT, fullNorm.data());
	glBindFramebuffer(GL_FRAMEBUFFER, 0);

	outPos.resize(rtWidth * rtHeight);
	outNormMat.resize(rtWidth * rtHeight);
	int stepX = width / rtWidth;
	int stepY = height / rtHeight;

	for (int y = 0; y < rtHeight; ++y) {
		for (int x = 0; x < rtWidth; ++x) {
			int srcIdx = (y * stepY) * width + (x * stepX);
			int dstIdx = y * rtWidth + x;
			outPos[dstIdx] = fullPos[srcIdx];
			outNormMat[dstIdx] = fullNorm[srcIdx];
		}
	}
}

void RenderPipeline::uploadRayTracedBuffer(const std::vector<glm::vec4> &rtPixels) {
	glBindTexture(GL_TEXTURE_2D, rayTracedTex);
	glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, rtWidth, rtHeight, GL_RGBA, GL_FLOAT, rtPixels.data());
}

void RenderPipeline::renderQuad() {
	glBindVertexArray(quadVertexArrayID);

	glEnableVertexAttribArray(0);
	glBindBuffer(GL_ARRAY_BUFFER, quadVertexBufferID);
	glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 0, 0);

	glEnableVertexAttribArray(1);
	glBindBuffer(GL_ARRAY_BUFFER, quadUVBufferID);
	glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 0, 0);

	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, quadIndexBufferID);

	// Draw the screen quad
	glDrawElements(
		GL_TRIANGLES,      // mode
		6,                 // number of indices
		GL_UNSIGNED_INT,   // type
		(void*)0           // element array buffer offset
	);

	glDisableVertexAttribArray(0);
	glDisableVertexAttribArray(1);
	glBindVertexArray(0);
}

// Bloom: a glow around everything that is too bright for the screen
void RenderPipeline::renderBloom() {
	glActiveTexture(GL_TEXTURE0);

	// Keep only the bright light of the image
	glBindFramebuffer(GL_FRAMEBUFFER, bloomFBO[0]);
	glViewport(0, 0, width / 2, height / 2);
	glUseProgram(brightProgramID);
	glBindTexture(GL_TEXTURE_2D, compositeHDRTex);
	glUniform1i(glGetUniformLocation(brightProgramID, "textureSampler"), 0);
	renderQuad();

	glUseProgram(blurProgramID);
	glUniform1i(glGetUniformLocation(blurProgramID, "textureSampler"), 0);
	GLuint directionID = glGetUniformLocation(blurProgramID, "direction");

	// Blur it three times, each time three times wider than before
	for (int distance = 1; distance <= 9; distance *= 3) {

		// Horizontal blur
		glBindFramebuffer(GL_FRAMEBUFFER, bloomFBO[1]);
		glViewport(0, 0, width / 2, height / 2);
		glBindTexture(GL_TEXTURE_2D, bloomTex[0]);
		glUniform2f(directionID, distance, 0);
		renderQuad();

		// Vertical blur
		glBindFramebuffer(GL_FRAMEBUFFER, bloomFBO[0]);
		glBindTexture(GL_TEXTURE_2D, bloomTex[1]);
		glUniform2f(directionID, 0, distance);
		renderQuad();

		// The same vertical blur again, but added to the full size image
		glBindFramebuffer(GL_FRAMEBUFFER, compositeFBO);
		glViewport(0, 0, width, height);
		glEnable(GL_BLEND);
		glBlendFunc(GL_ONE, GL_ONE);
		renderQuad();
		glDisable(GL_BLEND);
	}
}

// Verbatim depth 
void RenderPipeline::saveDepthTexture(GLuint fbo, std::string filename) {
	int channels = 3;

	std::vector<float> depth(width * height);
	glBindFramebuffer(GL_FRAMEBUFFER, fbo);
	glReadBuffer(GL_DEPTH_COMPONENT);
	glReadPixels(0, 0, width, height, GL_DEPTH_COMPONENT, GL_FLOAT, depth.data());
	glBindFramebuffer(GL_FRAMEBUFFER, 0);

	std::vector<unsigned char> img(width * height * 3);
	for (int i = 0; i < width * height; ++i) img[3*i] = img[3*i+1] = img[3*i+2] = depth[i] * 255;

	stbi_write_png(filename.c_str(), width, height, channels, img.data(), width * channels);
}

// Color screenshot readback using the exact same glBindFramebuffer + glReadPixels + stbi_write_png pattern
void RenderPipeline::saveScreenshot(GLuint fbo, int captureWidth, int captureHeight, std::string filename) {
	int channels = 3;

	std::vector<unsigned char> pixels(captureWidth * captureHeight * channels);
	glBindFramebuffer(GL_FRAMEBUFFER, fbo);
	glReadPixels(0, 0, captureWidth, captureHeight, GL_RGB, GL_UNSIGNED_BYTE, pixels.data());
	glBindFramebuffer(GL_FRAMEBUFFER, 0);

	int rowBytes = captureWidth * channels;
	std::vector<unsigned char> img(captureWidth * captureHeight * channels);
	for (int y = 0; y < captureHeight; ++y) {
		std::memcpy(&img[y * rowBytes], &pixels[(captureHeight - 1 - y) * rowBytes], rowBytes);
	}

	stbi_write_png(filename.c_str(), captureWidth, captureHeight, channels, img.data(), captureWidth * channels);
}

void RenderPipeline::cleanup() {
	glDeleteBuffers(1, &quadVertexBufferID);
	glDeleteBuffers(1, &quadUVBufferID);
	glDeleteBuffers(1, &quadIndexBufferID);
	glDeleteVertexArrays(1, &quadVertexArrayID);

	glDeleteFramebuffers(1, &gBufferFBO);
	glDeleteTextures(1, &gPosition);
	glDeleteTextures(1, &gNormalMat);
	glDeleteTextures(1, &gDirectHDR);
	glDeleteTextures(1, &gAlbedo);
	glDeleteTextures(1, &gDepth);

	glDeleteFramebuffers(1, &ssaoFBO);
	glDeleteFramebuffers(1, &ssaoBlurFBO);
	glDeleteTextures(1, &ssaoColorTex);
	glDeleteTextures(1, &ssaoBlurTex);
	glDeleteTextures(1, &ssaoNoiseTex);

	glDeleteFramebuffers(1, &compositeFBO);
	glDeleteTextures(1, &compositeHDRTex);
	glDeleteFramebuffers(2, bloomFBO);
	glDeleteTextures(2, bloomTex);
	glDeleteProgram(brightProgramID);
	glDeleteProgram(blurProgramID);

	glDeleteTextures(1, &rayTracedTex);
}