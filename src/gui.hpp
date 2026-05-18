#ifndef GUI_HPP
#define GUI_HPP

#include "clearview.hpp"
#include "input.hpp"
#include <GLFW/glfw3.h>

void initializeGUI(GLFWwindow *window);
void renderGUI(VisualizationParams &vizParams, std::vector<VolumeLayer> &activeLayers, float fps,
			   int frameWidth, int frameHeight);
void shutdownGUI();

#endif // GUI_HPP
