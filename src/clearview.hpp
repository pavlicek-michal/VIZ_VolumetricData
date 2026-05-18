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
	FOCUS_LAYER = 0,
	CONTEXT_LAYER = 1
};

enum ShaderType
{
	DIFFUSE = 0,
	COOL_TO_WARM,
	SKIN,
	BONE,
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