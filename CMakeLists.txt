cmake_minimum_required(VERSION 3.10)
project(VIZ_VolumeRendering)

set(CMAKE_CXX_STANDARD 17)

list(APPEND CMAKE_PREFIX_PATH "/opt/homebrew")

find_package(glfw3 REQUIRED)
find_package(glm REQUIRED)

add_executable(viz_app src/main.cpp)

if(APPLE)
    find_package(OpenGL REQUIRED)
    target_link_libraries(viz_app glfw ${OPENGL_LIBRARIES})
elseif(WIN32)
    target_link_libraries(viz_app glfw3 glm::glm opengl32)
endif()

set_target_properties(viz_app PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/..")