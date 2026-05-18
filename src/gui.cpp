#include "gui.hpp"
#include "imgui.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl3.h"

void initializeGUI(GLFWwindow *window)
{
	IMGUI_CHECKVERSION();
	ImGui::CreateContext();
	ImGuiIO &io = ImGui::GetIO();
	ImGui::StyleColorsDark();
	ImGui_ImplGlfw_InitForOpenGL(window, true);
	ImGui_ImplOpenGL3_Init("#version 410");
}

void renderGUI(VisualizationParams &vizParams, float fps, int frameWidth, int frameHeight)
{
	ImGui_ImplOpenGL3_NewFrame();
	ImGui_ImplGlfw_NewFrame();
	ImGui::NewFrame();

	ImGui::SetNextWindowPos(ImVec2(10, 10), ImGuiCond_FirstUseEver);
	ImGui::SetNextWindowSize(ImVec2(300, 400), ImGuiCond_FirstUseEver);
	ImGui::Begin("Visualization Controls");

	// Visualization mode selector
	const char *modes[] = {"DVR", "Bruckner", "Importance", "ClearView"};
	int modeInt = (int)vizParams.visualizationMode;
	if (ImGui::Combo("Visualization Mode", &modeInt, modes, IM_ARRAYSIZE(modes)))
	{
		vizParams.visualizationMode = (VisualisationMode)modeInt;
	}

	ImGui::Separator();
	ImGui::Text("Bruckner Parameters");
	ImGui::SliderFloat("Kt (transmittance)", &vizParams.kt, 0.0f, 3.0f);
	ImGui::SliderFloat("Ks (shadow)", &vizParams.ks, 0.0f, 2.0f);

	ImGui::Separator();
	ImGui::Text("Transfer Function");
	ImGui::SliderFloat("TF Scale", &vizParams.tfScale, 0.1f, 5.0f);
	ImGui::SliderFloat("TF Bias", &vizParams.tfBias, -1.0f, 1.0f);

	ImGui::Separator();
	if (ImGui::CollapsingHeader("Debug Info"))
	{
		ImGui::Text("FPS: %.1f", fps);
		ImGui::Text("Window Size: %d x %d", frameWidth, frameHeight);
	}

	ImGui::End();

	ImGui::Render();
	ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
}

void shutdownGUI()
{
	ImGui_ImplOpenGL3_Shutdown();
	ImGui_ImplGlfw_Shutdown();
	ImGui::DestroyContext();
}
