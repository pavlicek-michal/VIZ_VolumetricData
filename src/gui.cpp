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

void renderGUI(VisualizationParams &vizParams, std::vector<VolumeLayer> &activeLayers, float fps,
			   int frameWidth, int frameHeight)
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

	// Bruckner-specific parameters
	if (vizParams.visualizationMode == BRUCKNER)
	{
		ImGui::Text("Bruckner Parameters");
		ImGui::SliderFloat("Kt (transmittance)", &vizParams.kt, 0.0f, 3.0f);
		ImGui::SliderFloat("Ks (shadow)", &vizParams.ks, 0.0f, 2.0f);
		ImGui::Separator();
	}

	// Ray marching parameters (not for ClearView)
	if (vizParams.visualizationMode != CLEARVIEW)
	{
		ImGui::SliderInt("Num Steps", &vizParams.numSteps, 1, 512);
		ImGui::Separator();
	}

	// ClearView-specific parameters
	if (vizParams.visualizationMode == CLEARVIEW)
	{
		ImGui::Text("ClearView Parameters");
		ImGui::Separator();

		ImGui::SliderFloat("hotspotRadius", &vizParams.hotspotRadius, 0.1f, 0.5f);
		ImGui::SliderFloat("curvatureScale", &vizParams.curvatureScale, 0.1f, 10.0f);

		const char *importanceModes[] = {"Curvature-based", "Normal-Distance-based",
										 "View-Distance-based"};
		if (ImGui::Combo("Importance Mode", &vizParams.importanceMode, importanceModes,
						 IM_ARRAYSIZE(importanceModes)))
		{
			// vizParams.importanceMode = vizParams.importanceMode;
		}

		ImGui::Separator();
		ImGui::Text("Focus Border");
		ImGui::Checkbox("Enable Focus Border", &vizParams.focusBorderEnabled);
		ImGui::ColorEdit3("Focus Border Color", &vizParams.focusBorderColor.r);

		if (ImGui::CollapsingHeader("Active Layers", ImGuiTreeNodeFlags_DefaultOpen))
		{
			for (size_t i = 0; i < activeLayers.size(); i++)
			{
				ImGui::PushID(i);

				std::string label = "Layer " + std::to_string(i);
				if (ImGui::TreeNode(label.c_str()))
				{
					ImGui::SliderFloat("IsoValue", &activeLayers[i].isoValue, 0.0f, 1.0f);

					if (activeLayers[i].shaderType == ShaderType::DIFFUSE)
					{
						ImGui::ColorEdit3("Color", &activeLayers[i].color.r);
					}

					const char *shaderNames[] = {"DIFFUSE", "COOL_TO_WARM", "SKIN", "BONE"};
					int currentShader = (int)activeLayers[i].shaderType;
					if (ImGui::Combo("Shader Type", &currentShader, shaderNames,
									 IM_ARRAYSIZE(shaderNames)))
					{
						activeLayers[i].shaderType = (ShaderType)currentShader;
					}

					// 4. Layer Type Combo
					const char *layerTypeNames[] = {"FOCUS_LAYER", "CONTEXT_LAYER"};
					int currentLayerType = (int)activeLayers[i].layerType;
					if (ImGui::Combo("Layer Type", &currentLayerType, layerTypeNames,
									 IM_ARRAYSIZE(layerTypeNames)))
					{
						activeLayers[i].layerType = (LayerType)currentLayerType;
					}

					ImGui::TreePop();
				}
				ImGui::PopID();
				ImGui::Separator();
			}

			// Optional: Button to add a new default layer
			if (activeLayers.size() < 5 && ImGui::Button("Add Layer"))
			{
				activeLayers.push_back({0.5f, glm::vec3(1.0f), DIFFUSE, CONTEXT_LAYER});
			}

			if (activeLayers.size() > 0 && ImGui::Button("Remove Last Layer") &&
				!activeLayers.empty())
			{
				activeLayers.pop_back();
			}
		}
	}

	ImGui::Separator();
	if (ImGui::CollapsingHeader("Light Controls"))
	{
		ImGui::SliderFloat("Light Dir X", &vizParams.lightDirWorld.x, -1.0f, 1.0f);
		ImGui::SliderFloat("Light Dir Y", &vizParams.lightDirWorld.y, -1.0f, 1.0f);
		ImGui::SliderFloat("Light Dir Z", &vizParams.lightDirWorld.z, -1.0f, 1.0f);

		if (ImGui::Button("Normalize"))
		{
			vizParams.lightDirWorld = glm::normalize(vizParams.lightDirWorld);
		}
	}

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
