#include "src/logger.h"
#include <filesystem>
#include <iostream>
#include <windows.h>

//redo this, it's really messy

Logger& Logger::Get() {
    static Logger instance;
    return instance;
}

Logger::~Logger() {
    Shutdown();
}

bool Logger::Init(std::string_view filename) {
    std::lock_guard lock(m_mutex);
    if (m_initialized) return true;

    #ifndef NDEBUG
    AllocConsole();
    #endif

    SetConsoleTitleA("D3D9roEx Console");
    freopen_s(&m_console, "CONOUT$", "w", stdout);

    char modulePath[MAX_PATH]{};
    HMODULE hModule = nullptr;
    GetModuleHandleExA(
        GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
        reinterpret_cast<LPCSTR>(&Logger::Get),
        &hModule
    );
    GetModuleFileNameA(hModule, modulePath, MAX_PATH);

    auto logPath = std::filesystem::path(modulePath).parent_path() / filename;

    m_file.open(logPath, std::ios::out | std::ios::app);

    m_initialized = true;

    auto header = std::format("DX9toEx started at {}\n", GetTimestamp());
    if (m_console) fprintf(m_console, "\n%s\n", header.c_str());
    if (m_file.is_open()) {
        m_file << "\n================================================================\n"
               << "  " << header
               << "================================================================\n"
               << std::flush;
    }

    return true;
}

void Logger::Shutdown() {
    std::lock_guard lock(m_mutex);
    if (!m_initialized) return;

    Log(LogLevel::Info, "Session ended");

    if (m_file.is_open()) m_file.close();
    if (m_console) { fclose(m_console); m_console = nullptr; }
    FreeConsole();

    m_initialized = false;
}

void Logger::SetLevel(LogLevel level) {
    std::lock_guard lock(m_mutex);
    m_level = level;
}

void Logger::Log(LogLevel level, std::string_view message, std::source_location loc) {
    if (level < m_level) return;

    std::lock_guard lock(m_mutex);
    if (!m_initialized) return;

    auto levelStr = LevelToString(level);
    auto file = std::filesystem::path(loc.file_name()).filename().string();

    auto line = std::format("[{}] [{}] [{}:{}] {}\n",
        GetTimestamp(), levelStr, file, loc.line(), message);

    if (m_console) {
        fprintf(m_console, "%s", line.c_str());
        fflush(m_console);
    }

    if (m_file.is_open()) {
        m_file << line << std::flush;
    }
}

constexpr std::string_view Logger::LevelToString(LogLevel level) {
    switch (level) {
        case LogLevel::Trace: return "TRACE";
        case LogLevel::Debug: return "DEBUG";
        case LogLevel::Info:  return "INFO ";
        case LogLevel::Warn:  return "WARN ";
        case LogLevel::Error: return "ERROR";
        default:              return "?????";
    }
}

std::string Logger::GetTimestamp() const {
    auto now = std::chrono::system_clock::now();
    auto time = std::chrono::system_clock::to_time_t(now);
    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
        now.time_since_epoch()
    ).count() % 1000;

    std::tm tm{};
    localtime_s(&tm, &time);

    return std::format("{:04d}-{:02d}-{:02d} {:02d}:{:02d}:{:02d}.{:03d}",
        tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday,
        tm.tm_hour, tm.tm_min, tm.tm_sec, ms);
}