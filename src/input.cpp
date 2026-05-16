#include "input.hpp"
#include "imgui.h"

VisualisationMode currentVisualisationMode = DVR;
MousePositon currentMousePosition = {0.0, 0.0};

void key_callback(GLFWwindow *window, int key, int scancode, int action, int mods)
{
	if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS)
		glfwSetWindowShouldClose(window, true);

	// change mode
	if (action == GLFW_PRESS)
	{
		if (key == GLFW_KEY_1)
		{
			currentVisualisationMode = DVR;
			print(LogStatus::INFO, LogSystem::IO, "Switching visualisation mode", "DVR (0)");
		}
		else if (key == GLFW_KEY_2)
		{
			currentVisualisationMode = BRUCKNER;
			print(LogStatus::INFO, LogSystem::IO, "Switching visualisation mode", "BRUCKNER (1)");
		}
		else if (key == GLFW_KEY_3)
		{
			currentVisualisationMode = IMPORTANCE;
			print(LogStatus::INFO, LogSystem::IO, "Switching visualisation mode", "IMPORTANCE (2)");
		}
		else if (key == GLFW_KEY_4)
		{
			currentVisualisationMode = CLEARVIEW;
			print(LogStatus::INFO, LogSystem::IO, "Switching visualisation mode", "CLEARVIEW (3)");
		}
	}
}

bool clearviewMoveFocus = true;
glm::vec3 lockedHitPos = glm::vec3(0.0f);
bool captureNewHit = false;

void mouse_button_callback(GLFWwindow *window, int button, int action, int mods)
{
	bool leftMouseButtonPressed = false;
	if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS)
	{
		if (action == GLFW_PRESS)
		{
			clearviewMoveFocus = !clearviewMoveFocus;
			if (!clearviewMoveFocus)
				captureNewHit = true;
			print(LogStatus::INFO, LogSystem::IO, "Mouse Interaction", "Left button pressed");
		}
		else if (action == GLFW_RELEASE)
		{
			return;
		}
	}
}

struct VisualizationParams;

void processVisualizationInput(GLFWwindow *window, ImGuiIO &imguiIO, VisualizationParams &vizParams)
{
	if (!imguiIO.WantCaptureKeyboard)
	{
		if (glfwGetKey(window, GLFW_KEY_1) == GLFW_PRESS)
		{
			vizParams.visualizationMode = DVR;
			print(LogStatus::INFO, LogSystem::IO, "Switching visualisation mode", "DVR (0)");
		}
		else if (glfwGetKey(window, GLFW_KEY_2) == GLFW_PRESS)
		{
			vizParams.visualizationMode = BRUCKNER;
			print(LogStatus::INFO, LogSystem::IO, "Switching visualisation mode", "BRUCKNER (1)");
		}
		else if (glfwGetKey(window, GLFW_KEY_3) == GLFW_PRESS)
		{
			vizParams.visualizationMode = IMPORTANCE;
			print(LogStatus::INFO, LogSystem::IO, "Switching visualisation mode", "IMPORTANCE (2)");
		}
		else if (glfwGetKey(window, GLFW_KEY_4) == GLFW_PRESS)
		{
			vizParams.visualizationMode = CLEARVIEW;
			print(LogStatus::INFO, LogSystem::IO, "Switching visualisation mode", "CLEARVIEW (3)");
		}
	}

	static bool lastMouseButtonState = false;
	if (!imguiIO.WantCaptureMouse &&
		glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS)
	{
		if (!lastMouseButtonState)
		{
			clearviewMoveFocus = !clearviewMoveFocus;
			if (!clearviewMoveFocus)
				captureNewHit = true;
			print(LogStatus::INFO, LogSystem::IO, "Mouse Interaction", "Left button pressed");
			lastMouseButtonState = true;
		}
	}
	else
	{
		lastMouseButtonState = false;
	}
}
