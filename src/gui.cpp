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
			   int frameWidth, int frameHeight, int screenWidth, int screenHeight)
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
		if (ImGui::CollapsingHeader("Bruckner Parameters", ImGuiTreeNodeFlags_DefaultOpen))
		{
			ImGui::SliderFloat("Kt (transmittance)", &vizParams.kt, 1.5f, 6.0f);
			ImGui::SliderFloat("Ks (shadow)", &vizParams.ks, 0.4f, 3.0f);
		}
		ImGui::Separator();
	}

	// Ray marching parameters -not for ClearView
	if (ImGui::CollapsingHeader("Ray Marching Parameters", ImGuiTreeNodeFlags_DefaultOpen))
	{
		ImGui::SliderInt("Num Steps", &vizParams.numSteps, 1, 2048);
	}
	ImGui::Separator();
	ImGui::SeparatorText("Transfer Function");

	vizParams.tfChanged = false;

	for (int i = 0; i < vizParams.tfPoints.size(); ++i)
	{
		ImGui::PushID(i); // PushID ensures ImGui differentiates between elements in a loop

		// Density Slider
		//  prevent moving the (0.0) and (1.0) boundaries
		if (i > 0 && i < vizParams.tfPoints.size() - 1)
		{
			// Keep the UI slider fixed between 0.0 and 1.0 to prevent ImGui mouse mapping glitches
			if (ImGui::SliderFloat("Density", &vizParams.tfPoints[i].value, 0.0f, 1.0f))
			{
				vizParams.tfChanged = true;
			}

			// Manually clamp the value to not cross neighbors
			float minDensity = vizParams.tfPoints[i - 1].value;
			float maxDensity = vizParams.tfPoints[i + 1].value;

			if (vizParams.tfPoints[i].value < minDensity)
			{
				vizParams.tfPoints[i].value = minDensity;
			}
			if (vizParams.tfPoints[i].value > maxDensity)
			{
				vizParams.tfPoints[i].value = maxDensity;
			}
		}
		else
		{
			// display boundary points as read-only
			ImGui::Text("Density: %.2f (Boundary)", vizParams.tfPoints[i].value);
		}

		// color picker
		if (ImGui::ColorEdit4("Color", glm::value_ptr(vizParams.tfPoints[i].color),
							  ImGuiColorEditFlags_AlphaBar))
		{
			vizParams.tfChanged = true;
		}

		// remove Button
		if (i > 0 && i < vizParams.tfPoints.size() - 1)
		{
			ImGui::SameLine();
			if (ImGui::Button("Remove"))
			{
				vizParams.tfPoints.erase(vizParams.tfPoints.begin() + i);
				vizParams.tfChanged = true;
				ImGui::PopID();
				break; // Break the loop to avoid invalid iterators, UI will redraw next frame
			}
		}

		ImGui::PopID();
		ImGui::Separator();
	}

	// add button
	if (ImGui::Button("Add Point"))
	{
		// add a new white point in the middle
		vizParams.tfPoints.push_back({0.5f, glm::vec4(1.0f, 1.0f, 1.0f, 0.5f)});

		// sort ONLY when a new point is added
		std::sort(vizParams.tfPoints.begin(), vizParams.tfPoints.end(),
				  [](const TFPoint &a, const TFPoint &b) { return a.value < b.value; });

		vizParams.tfChanged = true;
	}

	// PINTO Importance-Aware Parameters
	if (vizParams.visualizationMode == IMPORTANCE)
	{
		if (ImGui::CollapsingHeader("Importance-Aware (PINTO) Parameters",
									ImGuiTreeNodeFlags_DefaultOpen))
		{
			ImGui::SliderFloat("Importance Sensitivity", &vizParams.pintoImportanceSensitivity,
							   0.1f, 20.0f);
			ImGui::SliderFloat("Visibility Scale", &vizParams.pintoVisibilityScale, 0.1f, 5.0f);
		}
		ImGui::Separator();
	}

	// ClearView-specific parameters
	if (vizParams.visualizationMode == CLEARVIEW)
	{
		if (ImGui::CollapsingHeader("ClearView Parameters", ImGuiTreeNodeFlags_DefaultOpen))
		{
			ImGui::SliderFloat("hotspotRadius", &vizParams.hotspotRadius, 0.1f, 0.5f);
			ImGui::SliderFloat("curvatureScale", &vizParams.curvatureScale, 0.1f, 10.0f);

			const char *importanceModes[] = {"Curvature-based", "Normal-Distance-based",
											 "View-Distance-based"};
			ImGui::Combo("Importance Mode", &vizParams.importanceMode, importanceModes,
						 IM_ARRAYSIZE(importanceModes));
		}

		if (ImGui::CollapsingHeader("Focus Border", ImGuiTreeNodeFlags_DefaultOpen))
		{
			ImGui::Checkbox("Enable Focus Border", &vizParams.focusBorderEnabled);
			ImGui::ColorEdit3("Focus Border Color", &vizParams.focusBorderColor.r);
		}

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
		ImGui::Text("Resolution: %d x %d", screenWidth, screenHeight);
		ImGui::Text("Framebuffer: %d x %d", frameWidth, frameHeight);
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
