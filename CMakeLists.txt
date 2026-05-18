cmake_minimum_required(VERSION 3.10)
project(VIZ_VolumeRendering)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

list(APPEND CMAKE_PREFIX_PATH "/opt/homebrew")

find_package(glfw3 REQUIRED)
find_package(glm REQUIRED)

set(IMGUI_SOURCES
    "${CMAKE_SOURCE_DIR}/external/imgui/imgui.cpp"
    "${CMAKE_SOURCE_DIR}/external/imgui/imgui_demo.cpp"
    "${CMAKE_SOURCE_DIR}/external/imgui/imgui_draw.cpp"
    "${CMAKE_SOURCE_DIR}/external/imgui/imgui_tables.cpp"
    "${CMAKE_SOURCE_DIR}/external/imgui/imgui_widgets.cpp"
    "${CMAKE_SOURCE_DIR}/external/imgui/backends/imgui_impl_glfw.cpp"
    "${CMAKE_SOURCE_DIR}/external/imgui/backends/imgui_impl_opengl3.cpp"
)

add_executable(viz_app src/main.cpp external/stb_image.h
    src/data.cpp
    src/data.hpp
    src/common.cpp
    src/common.hpp
    src/input.cpp
    src/input.hpp
    src/clearview.cpp
    src/clearview.hpp
    src/gui.cpp
    src/gui.hpp
    src/shader.cpp
    src/shader.hpp
    src/graphics.cpp
    src/graphics.hpp
    ${IMGUI_SOURCES}
)

target_compile_definitions(viz_app PUBLIC GL_SILENCE_DEPRECATION)
target_include_directories(viz_app PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/external"
    "${CMAKE_CURRENT_SOURCE_DIR}/external/imgui"
    "${CMAKE_CURRENT_SOURCE_DIR}/external/imgui/backends")

if(APPLE)
    find_package(OpenGL REQUIRED)
    target_link_libraries(viz_app glfw ${OPENGL_LIBRARIES})
elseif(WIN32)
    find_package(GLEW REQUIRED)
    # Vcpkg definuje target GLEW::GLEW nebo GLEW::glew,
    # pro jistotu použijeme proměnné, které fungují vždy:
    target_link_libraries(viz_app glfw ${GLEW_LIBRARIES} glm::glm opengl32)
    target_include_directories(viz_app PRIVATE ${GLEW_INCLUDE_DIRS})
    target_compile_definitions(viz_app PRIVATE IMGUI_IMPL_OPENGL_LOADER_GLEW)
endif()

set(HOOK_SOURCE "${CMAKE_SOURCE_DIR}/scripts/pre-commit-hook.sh")
set(HOOK_DEST "${CMAKE_SOURCE_DIR}/.git/hooks/pre-commit")

if(EXISTS "${HOOK_SOURCE}" AND EXISTS "${CMAKE_SOURCE_DIR}/.git")
    message(STATUS "Installing git pre-commit hook...")
    configure_file("${HOOK_SOURCE}" "${HOOK_DEST}" COPYONLY)
    
    execute_process(COMMAND chmod +x "${HOOK_DEST}")
else()
    message(WARNING "Pre-commit hook source NOT found at ${HOOK_SOURCE}. Hook not installed.")
endif()

set_target_properties(viz_app PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/..")