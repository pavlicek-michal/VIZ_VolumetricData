#ifndef GUI_HPP
#define GUI_HPP

#include "clearview.hpp"
#include "input.hpp"
#include <GLFW/glfw3.h>
#include <algorithm> // for sorting
#include <glm/gtc/type_ptr.hpp>

void initializeGUI(GLFWwindow *window);
void renderGUI(VisualizationParams &vizParams, std::vector<VolumeLayer> &activeLayers, float fps,
			   int frameWidth, int frameHeight, int screenWidth, int screenHeight);
void shutdownGUI();

#endif // GUI_HPP
