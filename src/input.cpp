#include "input.hpp"
#include "imgui.h"

VisualisationMode currentVisualisationMode = DVR;
MousePositon currentMousePosition = {0.0, 0.0};
MousePositon clickedMousePosition = {-1.0, -1.0};

bool clearviewMoveFocus = true;

static void switch_visualization_mode(int key, VisualisationMode &mode)
{
	if (key == GLFW_KEY_1)
	{
		mode = DVR;
		print(LogStatus::INFO, LogSystem::IO, "Switching visualisation mode", "DVR (0)");
	}
	else if (key == GLFW_KEY_2)
	{
		mode = BRUCKNER;
		print(LogStatus::INFO, LogSystem::IO, "Switching visualisation mode", "BRUCKNER (1)");
	}
	else if (key == GLFW_KEY_3)
	{
		mode = IMPORTANCE;
		print(LogStatus::INFO, LogSystem::IO, "Switching visualisation mode", "IMPORTANCE (2)");
	}
	else if (key == GLFW_KEY_4)
	{
		mode = CLEARVIEW;
		print(LogStatus::INFO, LogSystem::IO, "Switching visualisation mode", "CLEARVIEW (3)");
	}
}

void key_callback(GLFWwindow *window, int key, int scancode, int action, int mods)
{
	if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS)
		glfwSetWindowShouldClose(window, true);

	if (action == GLFW_PRESS)
		switch_visualization_mode(key, currentVisualisationMode);
}

void mouse_button_callback(GLFWwindow *window, int button, int action, int mods)
{
	if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS)
	{
		if (clickedMousePosition.x >= 0.0 && clickedMousePosition.y >= 0.0)
		{
			clickedMousePosition = {-1.0, -1.0};
		}
		else
		{
			clickedMousePosition = currentMousePosition;
		}
		print(LogStatus::INFO, LogSystem::IO, "Mouse Interaction", "Left button pressed");
	}
}

struct VisualizationParams;

void processVisualizationInput(GLFWwindow *window, ImGuiIO &imguiIO, VisualizationParams &vizParams)
{
	if (!imguiIO.WantCaptureKeyboard)
	{
		for (int key = GLFW_KEY_1; key <= GLFW_KEY_4; ++key)
		{
			if (glfwGetKey(window, key) == GLFW_PRESS)
			{
				switch_visualization_mode(key, vizParams.visualizationMode);
				if (key == GLFW_KEY_4)
					clearviewMoveFocus = true;
				break;
			}
		}
	}

	static bool lastMouseButtonState = false;
	if (!imguiIO.WantCaptureMouse &&
		glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_RIGHT) == GLFW_PRESS)
	{
		if (!lastMouseButtonState)
		{
			if (clickedMousePosition.x >= 0.0 && clickedMousePosition.y >= 0.0)
			{
				clickedMousePosition = {-1.0, -1.0};
			}
			else
			{
				clickedMousePosition = currentMousePosition;
			}
			print(LogStatus::INFO, LogSystem::IO, "Mouse Interaction", "Left button pressed");
			lastMouseButtonState = true;
		}
	}
	else
	{
		lastMouseButtonState = false;
	}
}
