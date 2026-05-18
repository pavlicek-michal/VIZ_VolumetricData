#include "input.hpp"
#include "imgui.h"
#include "imgui_impl_glfw.h"

#include <glm/gtc/constants.hpp> // pi/2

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

static void switch_visualization_mode(int key, VisualisationMode &mode)
{
	if (key == GLFW_KEY_1)
	{
		mode = DVR;
		print(LogStatus::INFO, LogSystem::IO, "Switching mode", "DVR (0)");
	}
	else if (key == GLFW_KEY_2)
	{
		mode = BRUCKNER;
		print(LogStatus::INFO, LogSystem::IO, "Switching mode", "BRUCKNER (1)");
	}
	else if (key == GLFW_KEY_3)
	{
		mode = IMPORTANCE;
		print(LogStatus::INFO, LogSystem::IO, "Switching mode", "IMPORTANCE (2)");
	}
	else if (key == GLFW_KEY_4)
	{
		mode = CLEARVIEW;
		print(LogStatus::INFO, LogSystem::IO, "Switching mode", "CLEARVIEW (3)");
	}
}

void key_callback(GLFWwindow *window, int key, int scancode, int action, int mods)
{
	// Send key event to ImGui
	ImGui_ImplGlfw_KeyCallback(window, key, scancode, action, mods);

	ImGuiIO &io = ImGui::GetIO();
	// Ignore if user is typing in ImGui
	if (io.WantCaptureKeyboard)
		return;

	// Close window on ESC
	if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS)
		glfwSetWindowShouldClose(window, true);

	// Change mode on key press
	if (action == GLFW_PRESS)
		switch_visualization_mode(key, currentVisualisationMode);
}

void mouse_button_callback(GLFWwindow *window, int button, int action, int mods)
{
	// handle to imgui
	ImGui_ImplGlfw_MouseButtonCallback(window, button, action, mods);

	ImGuiIO &io = ImGui::GetIO();
	if (io.WantCaptureMouse)
		return; // ignore if user clicked to imgui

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

void cursor_position_callback(GLFWwindow *window, double xpos, double ypos)
{
	// handle to imgui
	ImGui_ImplGlfw_CursorPosCallback(window, xpos, ypos);

	ImGuiIO &io = ImGui::GetIO();

	float dx = (float)(xpos - lastMouseX);
	float dy = (float)(ypos - lastMouseY);
	lastMouseX = xpos;
	lastMouseY = ypos;

	if (io.WantCaptureMouse)
		return; // Pokud je myš nad ImGui oknem, netoč kamerou

	if (isRotating)
	{
		float rotationSpeed = 0.005f;
		cameraYaw -= dx * rotationSpeed;
		cameraPitch -= dy * rotationSpeed;

		float maxPitch = glm::half_pi<float>() - 0.01f;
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

void scroll_callback(GLFWwindow *window, double xoffset, double yoffset)

{
	// handle to imgui
	ImGui_ImplGlfw_ScrollCallback(window, xoffset, yoffset);

	ImGuiIO &io = ImGui::GetIO();
	if (io.WantCaptureMouse)
		return; // ignore

	float zoomSpeed = 0.1f * cameraDistance;
	cameraDistance -= (float)yoffset * zoomSpeed;

	if (cameraDistance < 0.1f)
		cameraDistance = 0.1f;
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
