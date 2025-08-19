#pragma once

#include <fstream>
#include <string>

namespace segv_debug {

// Logging disabled: stub implementation
class SegvLogger {
public:
    static void Initialize() {}
    static void Log(const std::string &) {}
    static void LogPointer(const std::string &, void *) {}
    static void LogFunction(const std::string &) {}
    static void SignalHandler(int) {}
    static void Cleanup() {}
};

// Macros no-op
#define SEGV_LOG(msg)
#define SEGV_LOG_PTR(context, ptr)
#define SEGV_LOG_FUNC(func_name)

} // namespace segv_debug
