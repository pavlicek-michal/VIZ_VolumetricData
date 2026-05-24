#pragma once

/**
 * @file: input.hpp
 * @brief: Header file for mouse and keyboard handling.
 */

#include <GLFW/glfw3.h>
#include <glm/glm.hpp>

// camera state
extern glm::vec3 cameraTarget;
extern float cameraDistance;
extern float cameraYaw;
extern float cameraPitch;

struct TFPoint
{
	float value;	 // density value
	glm::vec4 color; // color at this density
};

void cursor_position_callback(GLFWwindow *window, double xpos, double ypos);
void scroll_callback(GLFWwindow *window, double xoffset, double yoffset);

#include "common.hpp"

struct MousePositon
{
	double x;
	double y;
};

extern MousePositon currentMousePosition;

void mouse_callback(GLFWwindow *window, double xpos, double ypos);

extern bool clearviewMoveFocus;
extern glm::vec3 lockedHitPos;
extern bool captureNewHit;
void mouse_button_callback(GLFWwindow *window, int button, int action, int mods);

enum VisualisationMode
{
	DVR = 0,
	BRUCKNER = 1,
	IMPORTANCE = 2,
	CLEARVIEW = 3
};

extern VisualisationMode currentVisualisationMode;

void key_callback(GLFWwindow *window, int key, int scancode, int action, int mods);

struct VisualizationParams
{
	VisualisationMode visualizationMode = DVR;

	// Bruckner
	float kt = 1.0f;
	float ks = 0.5f;
	// TODO: much better transform function must be created
	float tfScale = 1.0f;
	float tfBias = 0.0f;

	// CLEARVIEW
	float hotspotRadius = 0.2f;
	float curvatureScale = 0.5f;
	int importanceMode = 0;
	bool focusBorderEnabled = false;
	glm::vec3 focusBorderColor = glm::vec3(0.2f, 0.2f, 0.2f);

	// PINTO (Importance-Aware)
	float pintoImportanceSensitivity = 5.0f;
	float pintoVisibilityScale = 1.0f;

	// Ray marching
	int numSteps = 256;

	glm::vec3 lightDirWorld = glm::normalize(glm::vec3(0.0f, 0.0f, -1.0f));
	glm::vec3 lightPos = glm::vec3(2.0f, 2.0f, 2.0f);
	float timeRotation = 2.9f;

	std::vector<TFPoint> tfPoints;
	bool tfChanged = false; // to tell main() to update the GPU texture
};

struct ImGuiIO;

void processVisualizationInput(GLFWwindow *window, ImGuiIO &imguiIO,
							   VisualizationParams &vizParams);
