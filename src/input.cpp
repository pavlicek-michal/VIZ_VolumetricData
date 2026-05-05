#include "input.hpp"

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
