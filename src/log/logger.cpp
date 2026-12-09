#include "log/logger.hpp"

#include <chrono>
#include <cstdio>
#include <ctime>

#if defined(_WIN32)
#include <io.h>
#define OFC_ISATTY _isatty
#define OFC_FILENO _fileno
#else
#include <unistd.h>
#define OFC_ISATTY isatty
#define OFC_FILENO fileno
#endif

namespace ofc {

Logger& Logger::instance() {
    static Logger s;
    return s;
}

namespace {

const char* level_name(LogLevel l) {
    switch (l) {
        case LogLevel::Trace: return "TRACE";
        case LogLevel::Debug: return "DEBUG";
        case LogLevel::Info:  return "INFO";
        case LogLevel::Warn:  return "WARN";
        case LogLevel::Error: return "ERROR";
        default:              return "?";
    }
}

const char* level_color(LogLevel l) {
    switch (l) {
        case LogLevel::Trace: return "\033[90m";
        case LogLevel::Debug: return "\033[36m";
        case LogLevel::Info:  return "\033[32m";
        case LogLevel::Warn:  return "\033[33m";
        case LogLevel::Error: return "\033[31m";
        default:              return "";
    }
}

} // namespace

void Logger::vlog(LogLevel level, const char* fmt, va_list args) noexcept {
    if (level < level_) return;

    std::lock_guard<std::mutex> lock(mutex_);

    auto now = std::chrono::system_clock::now();
    auto t   = std::chrono::system_clock::to_time_t(now);
    auto ms  = std::chrono::duration_cast<std::chrono::milliseconds>(
        now.time_since_epoch()) % 1000;

    std::tm tm_buf{};
#if defined(_WIN32)
    localtime_s(&tm_buf, &t);
#else
    localtime_r(&t, &tm_buf);
#endif

    char timebuf[16];
    std::snprintf(timebuf, sizeof(timebuf), "%02d:%02d:%02d.%03d",
                  tm_buf.tm_hour, tm_buf.tm_min, tm_buf.tm_sec,
                  static_cast<int>(ms.count()));

    FILE* out = (level >= LogLevel::Warn) ? stderr : stdout;
    bool tty  = use_colors_ && OFC_ISATTY(OFC_FILENO(out));

    if (tty)
        std::fprintf(out, "%s[%s] [%-5s]%s ", level_color(level), timebuf,
                     level_name(level), "\033[0m");
    else
        std::fprintf(out, "[%s] [%-5s] ", timebuf, level_name(level));

    std::vfprintf(out, fmt, args);
    std::fputc('\n', out);
    std::fflush(out);
}

void Logger::trace(const char* fmt, ...) noexcept {
    va_list a; va_start(a, fmt); vlog(LogLevel::Trace, fmt, a); va_end(a);
}
void Logger::debug(const char* fmt, ...) noexcept {
    va_list a; va_start(a, fmt); vlog(LogLevel::Debug, fmt, a); va_end(a);
}
void Logger::info(const char* fmt, ...) noexcept {
    va_list a; va_start(a, fmt); vlog(LogLevel::Info, fmt, a); va_end(a);
}
void Logger::warn(const char* fmt, ...) noexcept {
    va_list a; va_start(a, fmt); vlog(LogLevel::Warn, fmt, a); va_end(a);
}
void Logger::error(const char* fmt, ...) noexcept {
    va_list a; va_start(a, fmt); vlog(LogLevel::Error, fmt, a); va_end(a);
}

} // namespace ofc