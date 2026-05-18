#include "input.hpp"
#include "imgui.h"

#include <algorithm> // for std::clamp

VisualisationMode currentVisualisationMode = DVR;
MousePositon currentMousePosition = {0.0, 0.0};
MousePositon clickedMousePosition = {-1.0, -1.0};

bool clearviewMoveFocus = true;

glm::vec3 cameraTarget = glm::vec3(0.0f, 0.0f, 0.0f);
float cameraDistance = 2.0f;
float cameraYaw = glm::radians(90.0f);
float cameraPitch = 0.0f;

bool isRotating = false;
bool isPanning = false;
double lastMouseX = 0.0;
double lastMouseY = 0.0;

void mouse_button_callback(GLFWwindow *window, int button, int action, int mods)
{
	ImGuiIO &io = ImGui::GetIO();
	if (io.WantCaptureMouse)
		return; // ignore if user clicks into the UI

	if (button == GLFW_MOUSE_BUTTON_LEFT)
	{
		if (action == GLFW_PRESS)
		{
			isRotating = true;
			if (clickedMousePosition.x >= 0.0 && clickedMousePosition.y >= 0.0)
				clickedMousePosition = {-1.0, -1.0};
			else
				clickedMousePosition = currentMousePosition;
			print(LogStatus::INFO, LogSystem::IO, "Mouse Interaction", "Left button pressed");
		}
		else if (action == GLFW_RELEASE)
		{
			isRotating = false;
		}
	}
	else if (button == GLFW_MOUSE_BUTTON_RIGHT || button == GLFW_MOUSE_BUTTON_MIDDLE)
	{
		if (action == GLFW_PRESS)
			isPanning = true;
		else if (action == GLFW_RELEASE)
			isPanning = false;
	}
}

// calculate camera position
void cursor_position_callback(GLFWwindow *window, double xpos, double ypos)
{
	ImGuiIO &io = ImGui::GetIO();
	float dx = (float)(xpos - lastMouseX);
	float dy = (float)(ypos - lastMouseY);
	lastMouseX = xpos;
	lastMouseY = ypos;

	if (io.WantCaptureMouse)
		return;

	if (isRotating)
	{
		float rotationSpeed = 0.005f;
		cameraYaw -= dx * rotationSpeed;
		cameraPitch -= dy * rotationSpeed;

		// float maxPitch = glm::half_pi<float>() - 0.01f;
		float maxPitch = 1.56f; // cca 90 degrees in radians
		cameraPitch = std::clamp(cameraPitch, -maxPitch, maxPitch);
	}

	if (isPanning)
	{
		float panSpeed = 0.001f * cameraDistance;
		glm::vec3 right = glm::vec3(cos(cameraYaw), 0.0f, -sin(cameraYaw));
		glm::vec3 up = glm::vec3(0.0f, 1.0f, 0.0f);

		cameraTarget -= right * dx * panSpeed;
		cameraTarget += up * dy * panSpeed;
	}
}

// scroll to zoom
void scroll_callback(GLFWwindow *window, double xoffset, double yoffset)
{
	ImGuiIO &io = ImGui::GetIO();
	if (io.WantCaptureMouse)
		return;

	float zoomSpeed = 0.1f * cameraDistance;
	cameraDistance -= (float)yoffset * zoomSpeed;

	if (cameraDistance < 0.1f)
		cameraDistance = 0.1f;
}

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
