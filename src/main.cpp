#include <iostream>

#if defined(__APPLE__)
    #include <OpenGL/gl3.h>
#else
    #include <GL/glew.h>  // Načte moderní OpenGL funkce na Windows
#endif

#include <GLFW/glfw3.h> // Musí být až po GLEW
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <fstream>
#include <sstream>
#include <string>
#include <format>

#include "data.hpp"

const unsigned int SCR_WIDTH = 800;
const unsigned int SCR_HEIGHT = 600;

enum VisualisationMode {DVR = 0, BRUCKNER = 1, IMPORTANCE =2, CLEARVIEW=3 };
int currentMode = BRUCKNER;

void key_callback(GLFWwindow* window, int key, int scancode, int action, int mods)
{
    if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);
        
    // change mode
    if (action == GLFW_PRESS) {
        if (key == GLFW_KEY_1) {
            currentMode = DVR;
            std::cout << "Mode changed to: DVR (0)" << std::endl;
        }
        else if (key == GLFW_KEY_2) {
            currentMode = BRUCKNER;
            std::cout << "Mode changed to: BRUCKNER (1)" << std::endl;
        }
        else if (key == GLFW_KEY_3) {
            currentMode = IMPORTANCE;
            std::cout << "Mode changed to: IMPORTANCE (2)" << std::endl;
        }
        else if (key == GLFW_KEY_4) {
            currentMode = CLEARVIEW;
            std::cout << "Mode changed to: CLEARVIEW (3)" << std::endl;
        }
    }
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

    GLFWwindow *window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, "Illustrative visualisation of volumetric data", NULL, NULL);
    if (window == NULL)
    {
        std::cerr << "Chyba: Nepodařilo se vytvořit GLFW okno" << std::endl;
        glfwTerminate();
        return -1;
    }
    glfwMakeContextCurrent(window);

    if (glewInit() != GLEW_OK) {
    std::cerr << "Error: Failed to initialize GLEW" << std::endl;
    return -1;
}
    glfwSetKeyCallback(window, key_callback);

    // LOADING CT DATA
    print(LogStatus::INFO, LogSystem::IO, "Loading .png CT data...", "");

    std::unique_ptr<VolumeData> volume = loadCTData();

    print(LogStatus::SUCCESS, LogSystem::IO, "Finished loading .png CT data", std::format("total_slices: {}", NUM_SLICES));

    // 3D TEXTURE CREATION
    GLuint volumeTexture;
    glGenTextures(1, &volumeTexture);
    glBindTexture(GL_TEXTURE_3D, volumeTexture);

    glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);

    glTexImage3D(GL_TEXTURE_3D, 0, GL_R16, SLICE_IMAGE_WIDTH, SLICE_IMAGE_HEIGHT, NUM_SLICES, 0, GL_RED, GL_UNSIGNED_SHORT, volume->buffer);

    // BOUNDING BOX
    float vertices[] = {
        // Position (x, y, z) Color (r, g, b)
        -0.5f, -0.5f, -0.44f, 0.0f, 0.0f, 0.0f, // 0: front-bottom-left
        0.5f, -0.5f, -0.44f, 1.0f, 0.0f, 0.0f,  // 1: front-bottom-right
        0.5f, 0.5f, -0.44f, 1.0f, 1.0f, 0.0f,   // 2: front-top-right
        -0.5f, 0.5f, -0.44f, 0.0f, 1.0f, 0.0f,  // 3: front-top-left
        -0.5f, -0.5f, 0.44f, 0.0f, 0.0f, 1.0f,  // 4: back-bottom-left
        0.5f, -0.5f, 0.44f, 1.0f, 0.0f, 1.0f,   // 5: back-bottom-right
        0.5f, 0.5f, 0.44f, 1.0f, 1.0f, 1.0f,    // 6: back-top-right
        -0.5f, 0.5f, 0.44f, 0.0f, 1.0f, 1.0f    // 7: back-top-left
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
    const char *vertSource = vertSourceStr.c_str();
    const char *fragSource = fragSourceStr.c_str();

    unsigned int vertexShader = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vertexShader, 1, &vertSource, NULL);
    glCompileShader(vertexShader);

    unsigned int fragmentShader = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fragmentShader, 1, &fragSource, NULL);
    glCompileShader(fragmentShader);

    unsigned int shaderProgram = glCreateProgram();
    glAttachShader(shaderProgram, vertexShader);
    glAttachShader(shaderProgram, fragmentShader);
    glLinkProgram(shaderProgram);

    // check that shaders compiled and linked successfully
    int success;
    char infoLog[512];
    glGetShaderiv(vertexShader, GL_COMPILE_STATUS, &success);
    if (!success)
    {
        glGetShaderInfoLog(vertexShader, 512, NULL, infoLog);
        print(LogStatus::ERROR, LogSystem::SHADER, "Vertex shader compilation failed", infoLog);
    }
    glGetShaderiv(fragmentShader, GL_COMPILE_STATUS, &success);
    if (!success)
    {
        glGetShaderInfoLog(fragmentShader, 512, NULL, infoLog);
        print(LogStatus::ERROR, LogSystem::SHADER, "Fragment shader compilation failed", infoLog);
    }
    glGetProgramiv(shaderProgram, GL_LINK_STATUS, &success);
    if (!success)
    {
        glGetProgramInfoLog(shaderProgram, 512, NULL, infoLog);
        print(LogStatus::ERROR, LogSystem::SHADER, "Shader linking failed", infoLog);
    }

    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);

    glBindVertexArray(0);


    //////
    GLuint tfTexture;
    glGenTextures(1, &tfTexture);
    glBindTexture(GL_TEXTURE_1D, tfTexture);

    // Simple TF data: 256 points, each RGBA
    float tfData[256 * 4];
    for (int i = 0; i < 256; ++i) {
        float t = i / 255.0f;
        tfData[i * 4 + 0] = t;        // R
        tfData[i * 4 + 1] = t * 0.5f; // G
        tfData[i * 4 + 2] = 1.0f - t; // B
        tfData[i * 4 + 3] = (t > 0.1f) ? t * 0.5f : 0.0f; // Alpha
    }

    glTexImage1D(GL_TEXTURE_1D, 0, GL_RGBA, 256, 0, GL_RGBA, GL_FLOAT, tfData);
    glTexParameteri(GL_TEXTURE_1D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_1D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_1D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    //////

    // rendering loop
    while (!glfwWindowShouldClose(window))
    {
if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true); // exit
        
        glClearColor(0.2f, 0.2f, 0.2f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        glEnable(GL_DEPTH_TEST);

        glUseProgram(shaderProgram);

        glm::vec3 cameraPos = glm::vec3(0.0f, 0.0f, 2.0f);

        glm::mat4 model = glm::mat4(1.0f);
        model = glm::rotate(model, (float)glfwGetTime() * 0.5f, glm::vec3(0.0f, 1.0f, 0.0f));
        model = glm::rotate(model, glm::radians(90.0f), glm::vec3(1.0f, 0.0f, 0.0f));
        glm::mat4 view = glm::lookAt(cameraPos, glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3(0.0f, 1.0f, 0.0f));
        glm::mat4 projection = glm::perspective(glm::radians(45.0f), (float)SCR_WIDTH / (float)SCR_HEIGHT, 0.1f, 100.0f);
        glm::mat4 mvp = projection * view * model;

        glm::vec3 objectCameraPos = glm::vec3(glm::inverse(model) * glm::vec4(cameraPos, 1.0f));

        int mvpLoc = glGetUniformLocation(shaderProgram, "uMVP");
        glUniformMatrix4fv(mvpLoc, 1, GL_FALSE, glm::value_ptr(mvp));

        int cameraPosLoc = glGetUniformLocation(shaderProgram, "uCameraPos");
        glUniform3fv(cameraPosLoc, 1, glm::value_ptr(objectCameraPos));

/////////
        // set current mode
        int modeLoc = glGetUniformLocation(shaderProgram, "uMode");
        glUniform1i(modeLoc, currentMode);
        // parameters for Bruckner
        glUniform1f(glGetUniformLocation(shaderProgram, "uKt"), 1.0f);
        glUniform1f(glGetUniformLocation(shaderProgram, "uKs"), 0.5f);


        glActiveTexture(GL_TEXTURE1); // Volume je na GL_TEXTURE0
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

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glfwTerminate();
    return 0;
}