#pragma once

#include <string>
#include <string_view>
#include <fstream>
#include <mutex>
#include <format>
#include <source_location>
#include <chrono>
#include <cstdio>

#include "WrappedCubeTexture9.hpp"

//rewrite all of this soon, it's really bad.


enum class LogLevel : int {
    Trace = 0,
    Debug = 1,
    Info  = 2,
    Warn  = 3,
    Error = 4
};

class Logger {
public:
    static Logger& Get();
    bool Init(std::string_view filename = "d3d9toex.log");
    void Shutdown();
    void SetLevel(LogLevel level);
    [[nodiscard]] LogLevel GetLevel() const { return m_level; }

    void Log(LogLevel level,
             std::string_view message,
             std::source_location loc = std::source_location::current());

    template<typename... Args>
    void LogFmt(LogLevel level,
                std::format_string<Args...> fmt,
                Args&&... args) {
        if (level < m_level) return;
        Log(level, std::format(fmt, std::forward<Args>(args)...), std::source_location::current());
    }

private:
    Logger() = default;
    ~Logger();

    Logger(const Logger&) = delete;
    Logger& operator=(const Logger&) = delete;

    static constexpr std::string_view LevelToString(LogLevel level);
    std::string GetTimestamp() const;

    std::ofstream m_file;
    FILE*         m_console{nullptr};
    std::mutex    m_mutex;
    LogLevel      m_level{LogLevel::Info}; //change this to change log level shown in logs
    bool          m_initialized{false};
};

#define LOG_TRACE(msg) Logger::Get().Log(LogLevel::Trace, msg)
#define LOG_DEBUG(msg) Logger::Get().Log(LogLevel::Debug, msg)
#define LOG_INFO(msg)  Logger::Get().Log(LogLevel::Info,  msg)
#define LOG_WARN(msg)  Logger::Get().Log(LogLevel::Warn,  msg)
#define LOG_ERROR(msg) Logger::Get().Log(LogLevel::Error, msg)

#define LOG_FMT(level, ...) \
    Logger::Get().Log(LogLevel::level, std::format(__VA_ARGS__))

#define LOG_HRESULT(hr, context) \
    do { if (FAILED(hr)) LOG_FMT(Error, "{} failed: HRESULT {:#010x}", context, static_cast<unsigned>(hr)); } while(0)