#ifndef __COMMON_HPP__
#define __COMMON_HPP__

#include <string>
#include <iostream>
#include <format>
#include <string_view>
#include <fstream>
#include <sstream>

const int NUM_SLICES = 113;
const int SLICE_IMAGE_WIDTH = 256;
const int SLICE_IMAGE_HEIGHT = 256;
constexpr std::string_view FILENAME_TEMPLATE = "data/cthead-16bit{:03}.png"; // needed cause std::format needs "" directly otherwise

enum class LogStatus
{
    SUCCESS,
    ERROR,
    INFO,
    WARNING
};
enum class LogSystem
{
    IO,
    GPU,
    APP,
    UI,
    SHADER
};

#define RESET "\033[0m"
#define RED "\033[31m"
#define GREEN "\033[32m"
#define YELLOW "\033[33m"
#define BLUE "\033[34m"
#define MAGENTA "\033[35m"
#define LIGHT_BLUE "\033[36m"

struct StatusVisuals
{
    std::string label;
    std::string color;
    std::string emoji;
};

/**
 * Simple logging function for consistent print formatting across the project
 * @param level Log level (e.g., LogStatus::SUCCESS, LogStatus::ERROR)
 * @param system Subsystem or module generating the log (e.g., LogSystem::IO, LogSystem::GPU)
 * @param msg Main log message
 * @param details Additional details or context for the log message
 */
void print(LogStatus status, LogSystem system, std::string msg, std::string details);

std::string loadShaderSource(const std::string &filePath);

#endif // __COMMON_HPP__