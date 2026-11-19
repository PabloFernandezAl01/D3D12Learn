#pragma once

#include "Color.h"

#include <cstddef>
#include <cstdarg>
#include <deque>
#include <string>

class Logger
{
public:
    enum class Level
    {
        Log,
        Warning,
        Error
    };

    static Utils::Color GetLevelColor(Level level);

    struct Entry
    {
        std::string message;
        Level level;
    };

    explicit Logger(std::size_t capacity = 2000);

    void Log(const char* format, ...);
    void Warning(const char* format, ...);
    void Error(const char* format, ...);

    // Used by the macros below to preserve the source location.
    void Write(Level level, const char* file, int line, const char* format, ...);

    // Adds already formatted text and also writes it to the debugger.
    void Add(const std::string& message, Level level = Level::Log);
    void Clear();

    // Shrinking the capacity discards the oldest entries. Zero disables storage.
    void SetCapacity(std::size_t capacity);
    std::size_t GetCapacity() const;

    // Entries are ordered from oldest to newest. Consume them before modifying the logger.
    const std::deque<Entry>& GetEntries() const;

private:
    void WriteV(Level level, const char* file, int line,
        const char* format, std::va_list args);

    std::deque<Entry> entries;
    std::size_t capacity;
};

// Pass a Logger instance explicitly; these macros do not depend on Application.
#define LOG(logger, ...) (logger).Write(Logger::Level::Log, __FILE__, __LINE__, __VA_ARGS__)
#define LOG_WARNING(logger, ...) (logger).Write(Logger::Level::Warning, __FILE__, __LINE__, __VA_ARGS__)
#define LOG_ERROR(logger, ...) (logger).Write(Logger::Level::Error, __FILE__, __LINE__, __VA_ARGS__)
