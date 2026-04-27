cmake_minimum_required(VERSION 3.10)
project(VIZ_VolumeRendering)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

list(APPEND CMAKE_PREFIX_PATH "/opt/homebrew")

find_package(glfw3 REQUIRED)
find_package(glm REQUIRED)

add_executable(viz_app src/main.cpp external/stb_image.h
    src/data.cpp
    src/data.hpp
    src/common.cpp
    src/common.hpp)

target_compile_definitions(viz_app PUBLIC GL_SILENCE_DEPRECATION)
target_include_directories(viz_app PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/external")

if(APPLE)
    find_package(OpenGL REQUIRED)
    target_link_libraries(viz_app glfw ${OPENGL_LIBRARIES})
elseif(WIN32)
    target_link_libraries(viz_app glfw3 glm::glm opengl32)
endif()

set_target_properties(viz_app PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/..")