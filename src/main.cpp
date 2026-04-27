#include <iostream>
#include <GLFW/glfw3.h>

#include "data.hpp"

const unsigned int SCR_WIDTH = 800;
const unsigned int SCR_HEIGHT = 600;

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

    GLFWwindow *window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, "Illustrative visualisation of volumetric data", NULL, NULL);
    if (window == NULL)
    {
        std::cerr << "Chyba: Nepodařilo se vytvořit GLFW okno" << std::endl;
        glfwTerminate();
        return -1;
    }
    glfwMakeContextCurrent(window);

    // LOADING CT DATA
    print(LogStatus::INFO, LogSystem::IO, "Loading .png CT data...", "");

    std::unique_ptr<VolumeData> volume = loadCTData();

    print(LogStatus::SUCCESS, LogSystem::IO, "Finished loading .png CT data", std::format("total_slices: {}", NUM_SLICES));

    while (!glfwWindowShouldClose(window))
    {
        if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
            glfwSetWindowShouldClose(window, true);

        glClearColor(0.2f, 0.2f, 0.2f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glfwTerminate();
    return 0;
}