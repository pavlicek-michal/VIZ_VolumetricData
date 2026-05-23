#ifndef GRAPHICS_HPP
#define GRAPHICS_HPP

#include <GL/gl.h>
#include <memory>
#include <vector>

#include <glm/glm.hpp>
#include <vector>

// point for the transfer function
struct TFPoint
{
	float value;	 // density
	glm::vec4 color; // color at that density
};

struct VolumeData;

struct GraphicsResources
{
	GLuint volumeTexture;
	GLuint quadVAO;
	GLuint quadVBO;
	GLuint boundingBoxVAO;
	GLuint boundingBoxVBO;
	GLuint boundingBoxEBO;
	GLuint transferFunctionTexture;
	GLuint clearViewFBO;
	std::vector<GLuint> clearViewPositionTextures;
	std::vector<GLuint> clearViewNormalTextures;
};

GraphicsResources createGraphicsResources(const VolumeData *volume, size_t numLayers,
										  unsigned int screenWidth, unsigned int screenHeight);

#endif // GRAPHICS_HPP
