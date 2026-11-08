#include "Logger.h"

#include <iostream>
#include <ctime>
#include <mutex>

namespace
{
    std::mutex logMutex;

    const char* levelName(LogLevel level)
    {
        switch (level)
        {
        case LogLevel::Info:
            return "INFO";

        case LogLevel::Warning:
            return "WARNING";

        case LogLevel::Error:
            return "ERROR";
        }

        return "UNKNOWN";
    }
}

void Logger::write(
    LogLevel level,
    const std::string& message)
{
    std::lock_guard<std::mutex> lock(logMutex);

    const auto timestamp = std::time(nullptr);
    std::tm localTime{};

#ifdef _WIN32
    localtime_s(&localTime, &timestamp);
#else
    localtime_r(&timestamp, &localTime);
#endif

    char timeBuffer[32]{};

    std::strftime(
        timeBuffer,
        sizeof(timeBuffer),
        "%Y-%m-%d %H:%M:%S",
        &localTime
    );

    std::ostream& output =
        level == LogLevel::Error ? std::cerr : std::cout;

    output
        << '[' << timeBuffer << ']'
        << " [" << levelName(level) << "] "
        << message
        << '\n';
}

void Logger::info(const std::string& message)
{
    write(LogLevel::Info, message);
}

void Logger::warning(const std::string& message)
{
    write(LogLevel::Warning, message);
}

void Logger::error(const std::string& message)
{
    write(LogLevel::Error, message);
}
