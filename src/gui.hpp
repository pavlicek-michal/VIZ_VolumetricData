#ifndef GUI_HPP
#define GUI_HPP

#include "input.hpp"
#include <GLFW/glfw3.h>

void initializeGUI(GLFWwindow *window);
void renderGUI(VisualizationParams &vizParams, float fps, int frameWidth, int frameHeight);
void shutdownGUI();

#endif // GUI_HPP
