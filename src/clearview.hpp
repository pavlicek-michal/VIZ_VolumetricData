#ifndef __CLEARVIEW_HPP__
#define __CLEARVIEW_HPP__

#include "common.hpp"

#include <format>
#include <glm/glm.hpp>
#include <iostream>
#include <memory>
#include <string>

enum LayerType
{
	FOCUS_LAYER,
	CONTEXT_LAYER
};

enum ShaderType
{
	TODO
};

struct VolumeLayer
{
	float isoValue;
	glm::vec3 color;
	ShaderType shaderType; // TODO: defined in the paper
	LayerType layerType;
};

extern std::vector<VolumeLayer> activeLayers;

#endif