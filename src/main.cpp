#include <iostream>

#if defined(__APPLE__)
#include <OpenGL/gl3.h>
#else
#include <GL/glew.h> // load functions for Windows
#endif

#include <GLFW/glfw3.h>
#include <format>
#include <fstream>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <sstream>
#include <string>
#include <vector>

#include "imgui.h"

#include "clearview.hpp"
#include "data.hpp"
#include "graphics.hpp"
#include "gui.hpp"
#include "input.hpp"
#include "shader.hpp"

extern MousePositon clickedMousePosition;

const unsigned int SCR_WIDTH = 1200;
const unsigned int SCR_HEIGHT = 800;

VisualizationParams vizParams;

void updateTransferFunctionTexture(GLuint textureID, const std::vector<TFPoint> &points)
{
	const int TF_SIZE = 256;
	std::vector<float> tfData(TF_SIZE * 4, 0.0f);

	for (int i = 0; i < TF_SIZE; ++i)
	{
		float t = (float)i / (float)(TF_SIZE - 1); // Current position 0.0 - 1.0

		// Find the two points that surround the current position 't'
		TFPoint left = points.front();
		TFPoint right = points.back();

		for (size_t p = 0; p < points.size() - 1; ++p)
		{
			if (t >= points[p].value && t <= points[p + 1].value)
			{
				left = points[p];
				right = points[p + 1];
				break;
			}
		}

		// Interpolate between left and right points
		float range = right.value - left.value;
		float mixFactor = (range > 0.0001f) ? (t - left.value) / range : 0.0f;

		glm::vec4 interpolatedColor = glm::mix(left.color, right.color, mixFactor);

		tfData[i * 4 + 0] = interpolatedColor.r;
		tfData[i * 4 + 1] = interpolatedColor.g;
		tfData[i * 4 + 2] = interpolatedColor.b;
		tfData[i * 4 + 3] = interpolatedColor.a;
	}

	// Upload new data to GPU
	glBindTexture(GL_TEXTURE_1D, textureID);
	glTexImage1D(GL_TEXTURE_1D, 0, GL_RGBA, TF_SIZE, 0, GL_RGBA, GL_FLOAT, tfData.data());

	// Set texture parameters
	glTexParameteri(GL_TEXTURE_1D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_1D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_1D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
}

int main()
{
	if (!glfwInit())
	{
		std::cerr << "Chyba: Nepodařilo se inicializovat GLFW" << std::endl;
		return -1;
	}

	glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
	glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 1);
	glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
	glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);

	GLFWwindow *window = glfwCreateWindow(
		SCR_WIDTH, SCR_HEIGHT, "Illustrative visualisation of volumetric data", NULL, NULL);
	if (window == NULL)
	{
		std::cerr << "Error, unable to create GLFW window" << std::endl;
		glfwTerminate();
		return -1;
	}
	glfwMakeContextCurrent(window);

#if !defined(__APPLE__)
	if (glewInit() != GLEW_OK)
	{
		std::cerr << "Error: Failed to initialize GLEW" << std::endl;
		return -1;
	}
#endif

	initializeGUI(window);

	activeLayers.push_back({0.2f, glm::vec3(0.27f, 0.27f, 0.38f), SKIN, CONTEXT_LAYER});
	activeLayers.push_back({0.35f, glm::vec3(0.86f, 0.7f, 0.7f), BONE, CONTEXT_LAYER});
	activeLayers.push_back({0.85f, glm::vec3(0.0f, 1.0, 0.0f), DIFFUSE, FOCUS_LAYER});

	// LOADING CT DATA
	print(LogStatus::INFO, LogSystem::IO, "Loading .png CT data...", "");

	std::unique_ptr<VolumeData> volume = loadCTData();

	print(LogStatus::SUCCESS, LogSystem::IO, "Finished loading .png CT data",
		  std::format("total_slices: {}", NUM_SLICES));

	// Create all GPU resources
	GraphicsResources gfx =
		createGraphicsResources(volume.get(), activeLayers.size(), SCR_WIDTH, SCR_HEIGHT);

	// TRANSFER FUNCTION SETUP
	// Define initial control points
	std::vector<TFPoint> tfPoints = {
		{0.00f, glm::vec4(0.0f, 0.0f, 0.0f, 0.0f)},
		{0.24f, glm::vec4(0.0f, 0.0f, 0.0f, 0.0f)},	 // Air / Noise
		{0.25f, glm::vec4(0.8f, 0.6f, 0.4f, 0.05f)}, // Skin start
		{0.40f, glm::vec4(0.8f, 0.6f, 0.4f, 0.05f)}, // Skin end
		{0.41f, glm::vec4(1.0f, 1.0f, 1.0f, 0.8f)},	 // Bone start
		{1.00f, glm::vec4(1.0f, 1.0f, 1.0f, 0.8f)}	 // Bone end
	};

	// Generate and upload the 1D texture to the GPU
	updateTransferFunctionTexture(gfx.transferFunctionTexture, tfPoints);
	// SHADERS
	ShaderPrograms shaderPrograms = createShaderPrograms();
	GLuint dvrProgram = shaderPrograms.dvr;
	GLuint brucknerProgram = shaderPrograms.bruckner;
	GLuint pintoProgram = shaderPrograms.pinto;
	GLuint compositeProgram = shaderPrograms.composite;
	GLuint clearViewProgram = shaderPrograms.clearView;

	glfwSetKeyCallback(window, key_callback);
	glfwSetMouseButtonCallback(window, mouse_button_callback);
	glfwSetCursorPosCallback(window, cursor_position_callback);
	glfwSetScrollCallback(window, scroll_callback);

	// rendering loop
	while (!glfwWindowShouldClose(window))
	{
		if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
		{
			glfwSetWindowShouldClose(window, true); // exit
		}

		ImGuiIO &imguiIO = ImGui::GetIO();
		processVisualizationInput(window, imguiIO, vizParams);

		int windowWidth, windowHeight;
		glfwGetWindowSize(window, &windowWidth, &windowHeight);
		int frameWidth, frameHeight;
		glfwGetFramebufferSize(window, &frameWidth, &frameHeight);

		glfwGetCursorPos(window, &currentMousePosition.x, &currentMousePosition.y);

		float fboMouseX = (float)currentMousePosition.x * ((float)SCR_WIDTH / (float)windowWidth);
		float fboMouseY = (float)currentMousePosition.y * ((float)SCR_HEIGHT / (float)windowHeight);

		// 2. Invert Y for OpenGL (bottom-left origin)
		fboMouseY = (float)SCR_HEIGHT - fboMouseY;

		// fancy math because i use retina macbook apparently, which uses some scaling
		currentMousePosition.x =
			(float)currentMousePosition.x * ((float)frameWidth / (float)windowWidth);
		currentMousePosition.y =
			(float)currentMousePosition.y * ((float)frameHeight / (float)windowHeight);

		currentMousePosition.y = frameHeight - currentMousePosition.y;

		glClearColor(0.0f, 0.0f, 0.0f, 1.0f);

		// SHADER
		GLuint shaderProgram = dvrProgram;
		switch (vizParams.visualizationMode)
		{
			case DVR:
				shaderProgram = dvrProgram;
				break;
			case BRUCKNER:
				shaderProgram = brucknerProgram;
				break;
			case IMPORTANCE:
				shaderProgram = pintoProgram;
				break;
			case CLEARVIEW:
				shaderProgram = clearViewProgram;
				break;
		}
		glUseProgram(shaderProgram);

		// MATH
		// model is now in place
		glm::mat4 model = glm::mat4(1.0f);
		// rotate by 90 deg
		model = glm::rotate(model, glm::radians(90.0f), glm::vec3(1.0f, 0.0f, 0.0f));

		// calculate camera from Yaw, Pitch, Distance
		glm::vec3 cameraPos;
		cameraPos.x = cameraTarget.x + cameraDistance * cos(cameraPitch) * sin(cameraYaw);
		cameraPos.y = cameraTarget.y + cameraDistance * sin(cameraPitch);
		cameraPos.z = cameraTarget.z + cameraDistance * cos(cameraPitch) * cos(cameraYaw);

		glm::vec3 lightDirWorld = vizParams.lightDirWorld;

		glm::mat4 view = glm::lookAt(cameraPos, cameraTarget, glm::vec3(0.0f, 1.0f, 0.0f));
		glm::mat4 projection = glm::perspective(
			glm::radians(45.0f), (float)frameWidth / (float)frameHeight, 0.1f, 100.0f);
		glm::mat4 mvp = projection * view * model;

		glm::vec3 objectCameraPos = glm::vec3(glm::inverse(model) * glm::vec4(cameraPos, 1.0f));
		glm::vec3 objectLightDir =
			glm::normalize(glm::vec3(glm::inverse(model) * glm::vec4(lightDirWorld, 0.0f)));

		// float timeRotation = vizParams.timeRotation;
		// float timeRotation = (float)glfwGetTime() * 0.5f;
		// model = glm::rotate(model, timeRotation, glm::vec3(0.0f, 1.0f, 0.0f));
		// model = glm::rotate(model, glm::radians(90.0f), glm::vec3(1.0f, 0.0f, 0.0f));
		// glm::mat4 view =
		// 	glm::lookAt(cameraPos, glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3(0.0f, 1.0f, 0.0f));
		// glm::mat4 projection = glm::perspective(
		// 	glm::radians(45.0f), (float)frameWidth / (float)frameHeight, 0.1f, 100.0f);
		// glm::mat4 mvp = projection * view * model;

		// glm::vec3 objectCameraPos = glm::vec3(glm::inverse(model) * glm::vec4(cameraPos, 1.0f));
		// glm::vec3 objectLightDir =
		// 	glm::normalize(glm::vec3(glm::inverse(model) * glm::vec4(lightDirWorld, 0.0f)));

		int mvpLoc = glGetUniformLocation(shaderProgram, "uMVP");
		int cameraPosLoc = glGetUniformLocation(shaderProgram, "uCameraPos");
		int mousePosLoc = glGetUniformLocation(shaderProgram, "uMousePos");
		int lightDirLoc = glGetUniformLocation(shaderProgram, "uLightDir");

		// Global uniforms
		glUniformMatrix4fv(mvpLoc, 1, GL_FALSE, glm::value_ptr(mvp));
		glUniform3fv(cameraPosLoc, 1, glm::value_ptr(objectCameraPos));
		glUniform2f(mousePosLoc, (float)currentMousePosition.x, (float)currentMousePosition.y);
		glUniform3fv(lightDirLoc, 1, glm::value_ptr(objectLightDir));
		glUniform1i(glGetUniformLocation(shaderProgram, "uNumSteps"), vizParams.numSteps);

		if (vizParams.visualizationMode == CLEARVIEW)
		{
			glBindFramebuffer(GL_FRAMEBUFFER, gfx.clearViewFBO);
			glViewport(0, 0, SCR_WIDTH, SCR_HEIGHT);
			glEnable(GL_DEPTH_TEST);

			glActiveTexture(GL_TEXTURE0);
			glBindTexture(GL_TEXTURE_3D, gfx.volumeTexture);
			glUniform1i(glGetUniformLocation(clearViewProgram, "uVolumeData"), 0);

			glBindVertexArray(gfx.boundingBoxVAO);

			for (size_t i = 0; i < activeLayers.size(); i++)
			{
				glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D,
									   gfx.clearViewPositionTextures[i], 0);
				glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT1, GL_TEXTURE_2D,
									   gfx.clearViewNormalTextures[i], 0);

				glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

				glUniform1f(glGetUniformLocation(clearViewProgram, "uIsoValue"),
							activeLayers[i].isoValue);

				glDrawElements(GL_TRIANGLES, 36, GL_UNSIGNED_INT, 0);
			}

			// PASS 2: Composite
			glBindFramebuffer(GL_FRAMEBUFFER, 0);
			glViewport(0, 0, frameWidth, frameHeight);
			glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
			glDisable(GL_DEPTH_TEST);

			glUseProgram(compositeProgram);

			glUniform1i(glGetUniformLocation(compositeProgram, "uNumSteps"), vizParams.numSteps);
			glUniform1i(glGetUniformLocation(compositeProgram, "uNumLayers"), activeLayers.size());

			glUniform1f(glGetUniformLocation(compositeProgram, "uHotspotRadius"),
						vizParams.hotspotRadius);
			glUniform1f(glGetUniformLocation(compositeProgram, "uCurvatureScale"),
						vizParams.curvatureScale);
			glUniform1i(glGetUniformLocation(compositeProgram, "uImportanceMode"),
						vizParams.importanceMode);
			glUniform1i(glGetUniformLocation(compositeProgram, "uFocusBorderEnabled"),
						vizParams.focusBorderEnabled ? GL_TRUE : GL_FALSE);
			glUniform3f(glGetUniformLocation(compositeProgram, "uFocusBorderColor"),
						vizParams.focusBorderColor.r, vizParams.focusBorderColor.g,
						vizParams.focusBorderColor.b);

			for (size_t i = 0; i < activeLayers.size(); i++)
			{
				glActiveTexture(GL_TEXTURE0 + (i * 2));
				glBindTexture(GL_TEXTURE_2D, gfx.clearViewPositionTextures[i]);
				std::string posName = "uPosTextures[" + std::to_string(i) + "]";
				glUniform1i(glGetUniformLocation(compositeProgram, posName.c_str()), (i * 2));

				glActiveTexture(GL_TEXTURE0 + (i * 2) + 1);
				glBindTexture(GL_TEXTURE_2D, gfx.clearViewNormalTextures[i]);
				std::string normName = "uNormTextures[" + std::to_string(i) + "]";
				glUniform1i(glGetUniformLocation(compositeProgram, normName.c_str()), (i * 2) + 1);

				std::string isoName = "uIsoValues[" + std::to_string(i) + "]";
				glUniform1f(glGetUniformLocation(compositeProgram, isoName.c_str()),
							activeLayers[i].isoValue);

				std::string colorName = "uColors[" + std::to_string(i) + "]";
				glUniform3f(glGetUniformLocation(compositeProgram, colorName.c_str()),
							activeLayers[i].color.r, activeLayers[i].color.g,
							activeLayers[i].color.b);

				std::string shaderName = "uShaderTypes[" + std::to_string(i) + "]";
				glUniform1i(glGetUniformLocation(compositeProgram, shaderName.c_str()),
							(int)activeLayers[i].shaderType);

				std::string typeName = "uLayerTypes[" + std::to_string(i) + "]";
				glUniform1i(glGetUniformLocation(compositeProgram, typeName.c_str()),
							(int)activeLayers[i].layerType);
			}

			glUniform2f(glGetUniformLocation(compositeProgram, "uResolution"), (float)frameWidth,
						(float)frameHeight);

			// mouse
			glm::vec2 hotspotPos = (clickedMousePosition.x >= 0.0 && clickedMousePosition.y >= 0.0)
									   ? glm::vec2(clickedMousePosition.x, clickedMousePosition.y)
									   : glm::vec2(currentMousePosition.x, currentMousePosition.y);
			glUniform2f(glGetUniformLocation(compositeProgram, "uMousePos"), hotspotPos.x,
						hotspotPos.y);

			glm::vec3 compositeLightDir = objectLightDir;
			glUniform3f(glGetUniformLocation(compositeProgram, "uCameraPos"), objectCameraPos.x,
						objectCameraPos.y, objectCameraPos.z);
			glUniform3f(glGetUniformLocation(compositeProgram, "uLightDir"), compositeLightDir.x,
						compositeLightDir.y, compositeLightDir.z);

			glBindVertexArray(gfx.quadVAO);
			glDrawArrays(GL_TRIANGLES, 0, 6);
		}
		else
		{
			glBindFramebuffer(GL_FRAMEBUFFER, 0);
			glViewport(0, 0, frameWidth, frameHeight);
			glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
			glEnable(GL_DEPTH_TEST);

			// UNIFORMS

			// parameters for Bruckner
			glUniform1f(glGetUniformLocation(shaderProgram, "uKt"), vizParams.kt);
			glUniform1f(glGetUniformLocation(shaderProgram, "uKs"), vizParams.ks);

			// parameters for PINTO (Importance-Aware)
			glUniform1f(glGetUniformLocation(shaderProgram, "uPintoImportanceSensitivity"),
						vizParams.pintoImportanceSensitivity);
			glUniform1f(glGetUniformLocation(shaderProgram, "uPintoVisibilityScale"),
						vizParams.pintoVisibilityScale);

			glActiveTexture(GL_TEXTURE1);
			glBindTexture(GL_TEXTURE_1D, gfx.transferFunctionTexture);
			glUniform1i(glGetUniformLocation(shaderProgram, "uTransferFunction"), 1);

			/////////

			// load the texture into the shader
			glActiveTexture(GL_TEXTURE0);
			glBindTexture(GL_TEXTURE_3D, gfx.volumeTexture);
			int volumeTexLoc = glGetUniformLocation(shaderProgram, "uVolumeData");
			glUniform1i(volumeTexLoc, 0);

			glBindVertexArray(gfx.boundingBoxVAO);
			glDrawElements(GL_TRIANGLES, 36, GL_UNSIGNED_INT, 0);
		}

		// Render GUI
		renderGUI(vizParams, activeLayers, ImGui::GetIO().Framerate, frameWidth, frameHeight,
				  SCR_WIDTH, SCR_HEIGHT);

		glfwSwapBuffers(window);
		glfwPollEvents();
	}

	shutdownGUI();

	glfwTerminate();
	return 0;
}