#if defined(__APPLE__)
#include <OpenGL/gl3.h>
#else
#include <GL/glew.h>
#endif

#include "common.hpp"
#include "data.hpp"
#include "graphics.hpp"

#include <iostream>
#include <vector>

GraphicsResources createGraphicsResources(const VolumeData *volume, size_t numLayers,
										  unsigned int screenWidth, unsigned int screenHeight)
{
	GraphicsResources resources;

	// 3D TEXTURE CREATION
	glGenTextures(1, &resources.volumeTexture);
	glBindTexture(GL_TEXTURE_3D, resources.volumeTexture);

	glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

	glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);

	glTexImage3D(GL_TEXTURE_3D, 0, GL_R16, SLICE_IMAGE_WIDTH, SLICE_IMAGE_HEIGHT, NUM_SLICES, 0,
				 GL_RED, GL_UNSIGNED_SHORT, volume->buffer);

	// QUAD GEOMETRY (for ClearView composite)
	float quadVertices[] = {-1.0f, 1.0f,  0.0f, 1.0f, -1.0f, -1.0f, 0.0f, 0.0f,
							1.0f,  -1.0f, 1.0f, 0.0f, -1.0f, 1.0f,	0.0f, 1.0f,
							1.0f,  -1.0f, 1.0f, 0.0f, 1.0f,	 1.0f,	1.0f, 1.0f};
	glGenVertexArrays(1, &resources.quadVAO);
	glGenBuffers(1, &resources.quadVBO);
	glBindVertexArray(resources.quadVAO);
	glBindBuffer(GL_ARRAY_BUFFER, resources.quadVBO);
	glBufferData(GL_ARRAY_BUFFER, sizeof(quadVertices), &quadVertices, GL_STATIC_DRAW);
	glEnableVertexAttribArray(0);
	glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void *)0);
	glEnableVertexAttribArray(1);
	glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void *)(2 * sizeof(float)));

	// BOUNDING BOX GEOMETRY
	float vertices[] = {
		// Position (x, y, z) Color (r, g, b)
		-0.5f, -0.5f, -0.44f, 0.0f, 0.0f, 0.0f, // 0: front-bottom-left
		0.5f,  -0.5f, -0.44f, 1.0f, 0.0f, 0.0f, // 1: front-bottom-right
		0.5f,  0.5f,  -0.44f, 1.0f, 1.0f, 0.0f, // 2: front-top-right
		-0.5f, 0.5f,  -0.44f, 0.0f, 1.0f, 0.0f, // 3: front-top-left
		-0.5f, -0.5f, 0.44f,  0.0f, 0.0f, 1.0f, // 4: back-bottom-left
		0.5f,  -0.5f, 0.44f,  1.0f, 0.0f, 1.0f, // 5: back-bottom-right
		0.5f,  0.5f,  0.44f,  1.0f, 1.0f, 1.0f, // 6: back-top-right
		-0.5f, 0.5f,  0.44f,  0.0f, 1.0f, 1.0f	// 7: back-top-left
	};

	unsigned int indices[] = {
		0, 1, 2, 2, 3, 0, // Front face
		4, 5, 6, 6, 7, 4, // Back face
		4, 0, 3, 3, 7, 4, // Left face
		1, 5, 6, 6, 2, 1, // Right face
		3, 2, 6, 6, 7, 3, // Top face
		4, 5, 1, 1, 0, 4  // Bottom face
	};

	glGenVertexArrays(1, &resources.boundingBoxVAO);
	glGenBuffers(1, &resources.boundingBoxVBO);
	glGenBuffers(1, &resources.boundingBoxEBO);

	glBindVertexArray(resources.boundingBoxVAO);

	glBindBuffer(GL_ARRAY_BUFFER, resources.boundingBoxVBO);
	glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, resources.boundingBoxEBO);
	glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_STATIC_DRAW);

	glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void *)0);
	glEnableVertexAttribArray(0);

	glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void *)(3 * sizeof(float)));
	glEnableVertexAttribArray(1);

	glBindVertexArray(0);

	// TRANSFER FUNCTION TEXTURE
	glGenTextures(1, &resources.transferFunctionTexture);
	glBindTexture(GL_TEXTURE_1D, resources.transferFunctionTexture);

	float tfData[256 * 4];
	for (int i = 0; i < 256; ++i)
	{
		float t = i / 255.0f;
		tfData[i * 4 + 0] = t;							  // R
		tfData[i * 4 + 1] = t * 0.5f;					  // G
		tfData[i * 4 + 2] = 1.0f - t;					  // B
		tfData[i * 4 + 3] = (t > 0.1f) ? t * 0.5f : 0.0f; // Alpha
	}

	glTexImage1D(GL_TEXTURE_1D, 0, GL_RGBA, 256, 0, GL_RGBA, GL_FLOAT, tfData);
	glTexParameteri(GL_TEXTURE_1D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_1D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_1D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);

	// CLEARVIEW TEXTURES
	resources.clearViewPositionTextures.resize(numLayers);
	resources.clearViewNormalTextures.resize(numLayers);

	for (size_t i = 0; i < numLayers; i++)
	{
		glGenTextures(1, &resources.clearViewPositionTextures[i]);
		glBindTexture(GL_TEXTURE_2D, resources.clearViewPositionTextures[i]);
		glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, screenWidth, screenHeight, 0, GL_RGBA, GL_FLOAT,
					 NULL);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

		glGenTextures(1, &resources.clearViewNormalTextures[i]);
		glBindTexture(GL_TEXTURE_2D, resources.clearViewNormalTextures[i]);
		glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, screenWidth, screenHeight, 0, GL_RGBA, GL_FLOAT,
					 NULL);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	}

	// CLEARVIEW FRAMEBUFFER
	glGenFramebuffers(1, &resources.clearViewFBO);
	glBindFramebuffer(GL_FRAMEBUFFER, resources.clearViewFBO);

	GLuint depthRBO;
	glGenRenderbuffers(1, &depthRBO);
	glBindRenderbuffer(GL_RENDERBUFFER, depthRBO);
	glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24, screenWidth, screenHeight);
	glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, depthRBO);

	glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D,
						   resources.clearViewPositionTextures[0], 0);
	glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT1, GL_TEXTURE_2D,
						   resources.clearViewNormalTextures[0], 0);

	GLuint attachments[2] = {GL_COLOR_ATTACHMENT0, GL_COLOR_ATTACHMENT1};
	glDrawBuffers(2, attachments);
	if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
		std::cout << "ERROR::FRAMEBUFFER:: Framebuffer is not complete!" << std::endl;

	return resources;
}
