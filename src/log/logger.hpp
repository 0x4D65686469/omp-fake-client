#pragma once

#include <cstdarg>
#include <mutex>

namespace ofc {

enum class LogLevel {
    Trace = 0,
    Debug,
    Info,
    Warn,
    Error,
    Off,
};

class Logger {
public:
    static Logger& instance();

    void set_level(LogLevel l) noexcept { level_ = l; }
    void set_colors(bool on) noexcept   { use_colors_ = on; }

    void trace(const char* fmt, ...) noexcept;
    void debug(const char* fmt, ...) noexcept;
    void info (const char* fmt, ...) noexcept;
    void warn (const char* fmt, ...) noexcept;
    void error(const char* fmt, ...) noexcept;

private:
    Logger() = default;
    void vlog(LogLevel level, const char* fmt, va_list args) noexcept;

    LogLevel level_ = LogLevel::Info;
    bool use_colors_ = true;
    std::mutex mutex_;
};

#define OFC_LOG_TRACE(...) ::ofc::Logger::instance().trace(__VA_ARGS__)
#define OFC_LOG_DEBUG(...) ::ofc::Logger::instance().debug(__VA_ARGS__)
#define OFC_LOG_INFO(...)  ::ofc::Logger::instance().info (__VA_ARGS__)
#define OFC_LOG_WARN(...)  ::ofc::Logger::instance().warn (__VA_ARGS__)
#define OFC_LOG_ERROR(...) ::ofc::Logger::instance().error(__VA_ARGS__)

} // namespace ofc