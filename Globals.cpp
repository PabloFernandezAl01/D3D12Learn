#include "Globals.h"

void log(const char* file, int line, const char* format, ...)
{
    char message[4096];
    char output[4096];

    va_list args;

    va_start(args, format);

    vsnprintf_s(
        message,
        sizeof(message),
        _TRUNCATE,
        format,
        args
    );

    va_end(args);

    _snprintf_s(
        output,
        sizeof(output),
        _TRUNCATE,
        "%s(%d): %s\n",
        file,
        line,
        message
    );

    OutputDebugStringA(output);
}
