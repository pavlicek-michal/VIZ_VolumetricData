#include <iostream>

#if defined(__APPLE__)
#include <OpenGL/gl3.h>
#else
#include <GL/glew.h> // Načte moderní OpenGL funkce na Windows
#endif

#include <GLFW/glfw3.h> // Musí být až po GLEW
#include <format>
#include <fstream>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <sstream>
#include <string>
#include <vector>

// ImGUI
#include "imgui.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl3.h"

#include "clearview.hpp"
#include "data.hpp"
#include "input.hpp"

const unsigned int SCR_WIDTH = 800;
const unsigned int SCR_HEIGHT = 600;

VisualizationParams vizParams;

GLuint compileSingleShader(GLenum type, const std::string &source)
{
	GLuint id = glCreateShader(type);
	const char *src = source.c_str();
	glShaderSource(id, 1, &src, nullptr);
	glCompileShader(id);

	int result;
	glGetShaderiv(id, GL_COMPILE_STATUS, &result);
	if (result == GL_FALSE)
	{
		int length;
		glGetShaderiv(id, GL_INFO_LOG_LENGTH, &length);
		std::vector<char> message(length);
		glGetShaderInfoLog(id, length, &length, &message[0]);

		print(LogStatus::ERROR, LogSystem::SHADER, "Shader compilation failed",
			  std::string(message.begin(), message.end()));

		glDeleteShader(id);
		return 0;
	}

	return id;
}

GLuint createShaderProgram(const std::string &vertexShaderSource,
						   const std::string &fragmentShaderSource)
{
	GLuint program = glCreateProgram();

	GLuint vs = compileSingleShader(GL_VERTEX_SHADER, vertexShaderSource);
	GLuint fs = compileSingleShader(GL_FRAGMENT_SHADER, fragmentShaderSource);

	glAttachShader(program, vs);
	glAttachShader(program, fs);
	glLinkProgram(program);
	glValidateProgram(program);

	glDeleteShader(vs);
	glDeleteShader(fs);

	return program;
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

	// Setup ImGui
	IMGUI_CHECKVERSION();
	ImGui::CreateContext();
	ImGuiIO &io = ImGui::GetIO();
	ImGui::StyleColorsDark();
	ImGui_ImplGlfw_InitForOpenGL(window, true);
	ImGui_ImplOpenGL3_Init("#version 410");

	// TODO: Implement ImGui tweaking
	VolumeLayer skinLayer = {0.2f, glm::vec3(0.83f, 0.83f, 1.0f), SKIN, CONTEXT_LAYER};
	VolumeLayer boneLayer = {0.35f, glm::vec3(0.86f, 0.7f, 0.7f), BONE, CONTEXT_LAYER};
	VolumeLayer enamelLayer = {0.85f, glm::vec3(0.0f, 1.0, 0.0f), DIFFUSE, FOCUS_LAYER};

	activeLayers.push_back(skinLayer);
	activeLayers.push_back(boneLayer);
	activeLayers.push_back(enamelLayer);

	// LOADING CT DATA
	print(LogStatus::INFO, LogSystem::IO, "Loading .png CT data...", "");

	std::unique_ptr<VolumeData> volume = loadCTData();

	print(LogStatus::SUCCESS, LogSystem::IO, "Finished loading .png CT data",
		  std::format("total_slices: {}", NUM_SLICES));

	// 3D TEXTURE CREATION
	GLuint volumeTexture;
	glGenTextures(1, &volumeTexture);
	glBindTexture(GL_TEXTURE_3D, volumeTexture);

	glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

	glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);

	glTexImage3D(GL_TEXTURE_3D, 0, GL_R16, SLICE_IMAGE_WIDTH, SLICE_IMAGE_HEIGHT, NUM_SLICES, 0,
				 GL_RED, GL_UNSIGNED_SHORT, volume->buffer);

	// SQUARE
	float quadVertices[] = {-1.0f, 1.0f,  0.0f, 1.0f, -1.0f, -1.0f, 0.0f, 0.0f,
							1.0f,  -1.0f, 1.0f, 0.0f, -1.0f, 1.0f,	0.0f, 1.0f,
							1.0f,  -1.0f, 1.0f, 0.0f, 1.0f,	 1.0f,	1.0f, 1.0f};
	unsigned int quadVAO, quadVBO;
	glGenVertexArrays(1, &quadVAO);
	glGenBuffers(1, &quadVBO);
	glBindVertexArray(quadVAO);
	glBindBuffer(GL_ARRAY_BUFFER, quadVBO);
	glBufferData(GL_ARRAY_BUFFER, sizeof(quadVertices), &quadVertices, GL_STATIC_DRAW);
	glEnableVertexAttribArray(0);
	glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void *)0);
	glEnableVertexAttribArray(1);
	glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void *)(2 * sizeof(float)));

	// BOUNDING BOX
	float vertices[] = {
		// Position (x, y, z) Color (r, g, b)
		-0.5f, -0.5f, -0.44f, 0.0f, 0.0f, 0.0f, // 0: front-bottom-left
		0.5f,  -0.5f, -0.44f, 1.0f, 0.0f, 0.0f, // 1: front-bottom-right
		0.5f,  0.5f,  -0.44f, 1.0f, 1.0f, 0.0f, // 2: front-top-right
		-0.5f, 0.5f,  -0.44f, 0.0f, 1.0f, 0.0f, // 3: front-top-left
		-0.5f, -0.5f, 0.44f,  0.0f, 0.0f, 1.0f, // 4: back-bottom-left
		0.5f,  -0.5f, 0.44f,  1.0f, 0.0f, 1.0f, // 5: back-bottom-right
		0.5f,  0.5f,  0.44f,  1.0f, 1.0f, 1.0f, // 6: back-top-right
		-0.5f, 0.5f,  0.44f,  0.0f, 1.0f, 1.0f	// 7: back-top-left
	};

	unsigned int indices[] = {
		0, 1, 2, 2, 3, 0, // Front face
		4, 5, 6, 6, 7, 4, // Back face
		4, 0, 3, 3, 7, 4, // Left face
		1, 5, 6, 6, 2, 1, // Right face
		3, 2, 6, 6, 7, 3, // Top face
		4, 5, 1, 1, 0, 4  // Bottom face
	};

	unsigned int VAO, VBO, EBO;
	glGenVertexArrays(1, &VAO);
	glGenBuffers(1, &VBO);
	glGenBuffers(1, &EBO);

	glBindVertexArray(VAO);

	glBindBuffer(GL_ARRAY_BUFFER, VBO);
	glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
	glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_STATIC_DRAW);

	glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void *)0);
	glEnableVertexAttribArray(0);

	glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void *)(3 * sizeof(float)));
	glEnableVertexAttribArray(1);

	// SHADERS
	std::string vertSourceStr = loadShaderSource("shaders/shader.vert");
	std::string fragSourceStr = loadShaderSource("shaders/shader.frag");

	std::string dvrCode = "#version 410 core\n#define MODE_DVR\n" + fragSourceStr;
	std::string brucknerCode = "#version 410 core\n#define MODE_BRUCKNER\n" + fragSourceStr;
	std::string pintoCode = "#version 410 core\n#define MODE_PINTO\n" + fragSourceStr;

	GLuint dvrProgram = createShaderProgram(vertSourceStr, dvrCode);
	GLuint brucknerProgram = createShaderProgram(vertSourceStr, brucknerCode);
	GLuint pintoProgram = createShaderProgram(vertSourceStr, pintoCode);

	std::string compVert = loadShaderSource("shaders/composite.vert");
	std::string compFrag = loadShaderSource("shaders/composite.frag");
	GLuint compositeProgram = createShaderProgram(compVert, compFrag);

	std::string clearviewFrag = loadShaderSource("shaders/clearview.frag");
	GLuint clearViewProgram = createShaderProgram(vertSourceStr, clearviewFrag);

	glBindVertexArray(0);

	//////
	GLuint tfTexture;
	glGenTextures(1, &tfTexture);
	glBindTexture(GL_TEXTURE_1D, tfTexture);

	// Simple TF data: 256 points, each RGBA
	float tfData[256 * 4];
	for (int i = 0; i < 256; ++i)
	{
		float t = i / 255.0f;
		tfData[i * 4 + 0] = t;							  // R
		tfData[i * 4 + 1] = t * 0.5f;					  // G
		tfData[i * 4 + 2] = 1.0f - t;					  // B
		tfData[i * 4 + 3] = (t > 0.1f) ? t * 0.5f : 0.0f; // Alpha
	}

	glTexImage1D(GL_TEXTURE_1D, 0, GL_RGBA, 256, 0, GL_RGBA, GL_FLOAT, tfData);
	glTexParameteri(GL_TEXTURE_1D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_1D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_1D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	//////

	// textures for clearview
	std::vector<GLuint> clearviewPositionTextures(activeLayers.size());
	std::vector<GLuint> clearviewNormalTextures(activeLayers.size());

	for (int i = 0; i < activeLayers.size(); i++)
	{
		glGenTextures(1, &clearviewPositionTextures[i]);
		glBindTexture(GL_TEXTURE_2D, clearviewPositionTextures[i]);
		glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, SCR_WIDTH, SCR_HEIGHT, 0, GL_RGBA, GL_FLOAT,
					 NULL);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

		glGenTextures(1, &clearviewNormalTextures[i]);
		glBindTexture(GL_TEXTURE_2D, clearviewNormalTextures[i]);
		glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, SCR_WIDTH, SCR_HEIGHT, 0, GL_RGBA, GL_FLOAT,
					 NULL);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	}

	// fbos for clearview
	GLuint clearViewFBO;
	glGenFramebuffers(1, &clearViewFBO);
	glBindFramebuffer(GL_FRAMEBUFFER, clearViewFBO);

	// Create depth renderbuffer
	GLuint depthRBO;
	glGenRenderbuffers(1, &depthRBO);
	glBindRenderbuffer(GL_RENDERBUFFER, depthRBO);
	glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24, SCR_WIDTH, SCR_HEIGHT);
	glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, depthRBO);

	// Attach first layer textures for validation
	glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D,
						   clearviewPositionTextures[0], 0);
	glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT1, GL_TEXTURE_2D,
						   clearviewNormalTextures[0], 0);

	// Multi render target
	GLuint attachments[2] = {GL_COLOR_ATTACHMENT0, GL_COLOR_ATTACHMENT1};
	glDrawBuffers(2, attachments);
	if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
		std::cout << "ERROR::FRAMEBUFFER:: Framebuffer is not complete!" << std::endl;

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
		glm::vec3 cameraPos = glm::vec3(0.0f, 0.0f, 2.0f);

		glm::mat4 model = glm::mat4(1.0f);
		float timeRotation = (float)glfwGetTime() * 0.5f;
		// timeRotation = 2.4f;
		model = glm::rotate(model, timeRotation, glm::vec3(0.0f, 1.0f, 0.0f));
		model = glm::rotate(model, glm::radians(90.0f), glm::vec3(1.0f, 0.0f, 0.0f));
		glm::mat4 view =
			glm::lookAt(cameraPos, glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3(0.0f, 1.0f, 0.0f));
		glm::mat4 projection = glm::perspective(
			glm::radians(45.0f), (float)frameWidth / (float)frameHeight, 0.1f, 100.0f);
		glm::mat4 mvp = projection * view * model;

		glm::vec3 objectCameraPos = glm::vec3(glm::inverse(model) * glm::vec4(cameraPos, 1.0f));

		int mvpLoc = glGetUniformLocation(shaderProgram, "uMVP");
		int cameraPosLoc = glGetUniformLocation(shaderProgram, "uCameraPos");
		int mousePosLoc = glGetUniformLocation(shaderProgram, "uMousePos");

		// Global uniforms
		glUniformMatrix4fv(mvpLoc, 1, GL_FALSE, glm::value_ptr(mvp));
		glUniform3fv(cameraPosLoc, 1, glm::value_ptr(objectCameraPos));
		glUniform2f(mousePosLoc, (float)currentMousePosition.x, (float)currentMousePosition.y);

		if (vizParams.visualizationMode == CLEARVIEW)
		{
			glBindFramebuffer(GL_FRAMEBUFFER, clearViewFBO);
			glViewport(0, 0, SCR_WIDTH, SCR_HEIGHT);
			glEnable(GL_DEPTH_TEST);

			glActiveTexture(GL_TEXTURE0);
			glBindTexture(GL_TEXTURE_3D, volumeTexture);
			glUniform1i(glGetUniformLocation(clearViewProgram, "uVolumeData"), 0);

			glBindVertexArray(VAO);

			for (size_t i = 0; i < activeLayers.size(); i++)
			{
				glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D,
									   clearviewPositionTextures[i], 0);
				glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT1, GL_TEXTURE_2D,
									   clearviewNormalTextures[i], 0);

				glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

				glUniform1f(glGetUniformLocation(clearViewProgram, "uIsoValue"),
							activeLayers[i].isoValue);

				glDrawElements(GL_TRIANGLES, 36, GL_UNSIGNED_INT, 0);
			}

			// saving the position of clearview focus
			if (captureNewHit)
			{
				glBindFramebuffer(GL_FRAMEBUFFER, clearViewFBO);
				glReadBuffer(GL_COLOR_ATTACHMENT0);

				float pixel[4];
				glReadPixels((int)fboMouseX, (int)fboMouseY, 1, 1, GL_RGBA, GL_FLOAT, pixel);

				lockedHitPos = glm::vec3(pixel[0], pixel[1], pixel[2]);

				currentMousePosition.x = -1.0;
				currentMousePosition.y = -1.0;

				captureNewHit = false;

				std::cout << "Locked 3D Hit: " << lockedHitPos.x << ", " << lockedHitPos.y << ", "
						  << lockedHitPos.z << std::endl;
			}

			// PASS 2: Composite
			glBindFramebuffer(GL_FRAMEBUFFER, 0);
			glViewport(0, 0, frameWidth, frameHeight);
			glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
			glDisable(GL_DEPTH_TEST);

			glUseProgram(compositeProgram);

			glUniform1i(glGetUniformLocation(compositeProgram, "uNumLayers"), activeLayers.size());

			for (size_t i = 0; i < activeLayers.size(); i++)
			{
				glActiveTexture(GL_TEXTURE0 + (i * 2));
				glBindTexture(GL_TEXTURE_2D, clearviewPositionTextures[i]);
				std::string posName = "uPosTextures[" + std::to_string(i) + "]";
				glUniform1i(glGetUniformLocation(compositeProgram, posName.c_str()), (i * 2));

				glActiveTexture(GL_TEXTURE0 + (i * 2) + 1);
				glBindTexture(GL_TEXTURE_2D, clearviewNormalTextures[i]);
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
			glUniform2f(glGetUniformLocation(compositeProgram, "uMousePos"),
						(float)currentMousePosition.x, (float)currentMousePosition.y);
			glUniform3f(glGetUniformLocation(compositeProgram, "uSavedHit"), lockedHitPos.x,
						lockedHitPos.y, lockedHitPos.z);

			glm::vec3 cameraPos = glm::vec3(0.0f, 0.0f, 2.0f);
			glm::vec3 objectCameraPos = glm::vec3(glm::inverse(model) * glm::vec4(cameraPos, 1.0f));
			glUniform3f(glGetUniformLocation(compositeProgram, "uCameraPos"), objectCameraPos.x,
						objectCameraPos.y, objectCameraPos.z);

			glBindVertexArray(quadVAO);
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

			glActiveTexture(GL_TEXTURE1);
			glBindTexture(GL_TEXTURE_1D, tfTexture);
			glUniform1i(glGetUniformLocation(shaderProgram, "uTransferFunction"), 1);

			/////////

			// load the texture into the shader
			glActiveTexture(GL_TEXTURE0);
			glBindTexture(GL_TEXTURE_3D, volumeTexture);
			int volumeTexLoc = glGetUniformLocation(shaderProgram, "uVolumeData");
			glUniform1i(volumeTexLoc, 0);

			glBindVertexArray(VAO);
			glDrawElements(GL_TRIANGLES, 36, GL_UNSIGNED_INT, 0);
		}

		// ImGui UI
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
			ImGui::Text("FPS: %.1f", ImGui::GetIO().Framerate);
			ImGui::Text("Window Size: %d x %d", frameWidth, frameHeight);
		}

		ImGui::End();

		ImGui::Render();
		ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

		glfwSwapBuffers(window);
		glfwPollEvents();
	}

	ImGui_ImplOpenGL3_Shutdown();
	ImGui_ImplGlfw_Shutdown();
	ImGui::DestroyContext();

	glfwTerminate();
	return 0;
}