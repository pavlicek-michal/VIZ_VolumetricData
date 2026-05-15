/**
 * @file: input.hpp
 * @brief: Header file for mouse and keyboard handling.
 */

#include <GLFW/glfw3.h>
#include <glm/glm.hpp>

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
