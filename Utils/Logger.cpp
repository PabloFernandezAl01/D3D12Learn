#include "Globals.h"
#include "Logger.h"

#include <cstdio>

Logger::Logger(std::size_t capacity) : capacity(capacity) {}

Utils::Color Logger::GetLevelColor(Level level)
{
    switch (level)
    {
        case Level::Warning:
            return Utils::Colors::Yellow;
        case Level::Error:
            return Utils::Colors::Red;
        case Level::Log:
        default:
            return Utils::Colors::White;
    }
}

void Logger::Log(const char* format, ...)
{
    std::va_list args;
    va_start(args, format);
    WriteV(Level::Log, nullptr, 0, format, args);
    va_end(args);
}

void Logger::Warning(const char* format, ...)
{
    std::va_list args;
    va_start(args, format);
    WriteV(Level::Warning, nullptr, 0, format, args);
    va_end(args);
}

void Logger::Error(const char* format, ...)
{
    std::va_list args;
    va_start(args, format);
    WriteV(Level::Error, nullptr, 0, format, args);
    va_end(args);
}

void Logger::Write(Level level, const char* file, int line, const char* format, ...)
{
    std::va_list args;
    va_start(args, format);
    WriteV(level, file, line, format, args);
    va_end(args);
}

void Logger::WriteV(Level level, const char* file, int line,
    const char* format, std::va_list args)
{
    char message[4096] = {};
    vsnprintf_s(message, sizeof(message), _TRUNCATE, format, args);

    if (file)
        Add(std::string(file) + "(" + std::to_string(line) + "): " + message, level);
    else
        Add(message, level);
}

void Logger::Add(const std::string& message, Level level)
{
    const char* prefix = "[Log] ";
    if (level == Level::Warning)
        prefix = "[Warning] ";
    else if (level == Level::Error)
        prefix = "[Error] ";

    std::string output = prefix + message;
    if (output.back() != '\n')
        output += '\n';
    OutputDebugStringA(output.c_str());

    if (capacity == 0)
        return;

    entries.push_back({ message, level });

    if (entries.size() > capacity)
        entries.pop_front();
}

void Logger::Clear()
{
    entries.clear();
}

void Logger::SetCapacity(std::size_t capacity)
{
    this->capacity = capacity;

    while (entries.size() > capacity)
        entries.pop_front();
}

std::size_t Logger::GetCapacity() const
{
    return capacity;
}

const std::deque<Logger::Entry>& Logger::GetEntries() const
{
    return entries;
}
