#include "common.hpp"

StatusVisuals getVisuals(LogStatus status)
{
    switch (status)
    {
    case LogStatus::SUCCESS:
        return {"SUCCESS", GREEN, "✅"};
    case LogStatus::ERROR:
        return {"ERROR", RED, "❌"};
    case LogStatus::WARNING:
        return {"WARNING", YELLOW, "⚠️ "};
    case LogStatus::INFO:
        return {"INFO", BLUE, "ℹ️ "};
    default:
        return {"UNKNOWN", RESET, "❓"};
    }
}

std::string systemToString(LogSystem system)
{
    switch (system)
    {
    case LogSystem::IO:
        return "IO";
    case LogSystem::GPU:
        return "GPU";
    case LogSystem::APP:
        return "APP";
    case LogSystem::UI:
        return "UI";
    case LogSystem::SHADER:
        return "SHADER";
    default:
        return "UNKNOWN";
    }
}

void print(LogStatus status, LogSystem system, std::string msg, std::string details = "")
{
    auto visuals = getVisuals(status);
    std::string sysStr = systemToString(system);

    std::cout << std::format("{}[{} {}]{} | {}[{}]{} | {}",
                             visuals.color, visuals.label, visuals.emoji, RESET,
                             LIGHT_BLUE, sysStr, RESET, msg);

    if (!details.empty())
    {
        std::cout << std::format(" | {}{}{}", MAGENTA, details, RESET);
    }

    std::cout << std::endl;

    if (status == LogStatus::ERROR)
    {
        std::exit(EXIT_FAILURE);
    }
}

std::string loadShaderSource(const std::string &filePath)
{
    std::ifstream file(filePath);
    if (!file.is_open())
    {
        print(LogStatus::ERROR, LogSystem::IO, "Could not open shader file", filePath);
        return "";
    }

    std::stringstream buffer;
    buffer << file.rdbuf();
    return buffer.str();
}