#include <atomic>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <mutex>
#include <string>
#include <windows.h>

#include "src/logger.h"

namespace {

    std::mutex           g_mutex;
    std::ofstream        g_file;
    std::atomic<logger::Level> g_level{logger::Level::Info};
    bool                 g_console  = false;
    bool                 g_initialized = false;
    FILE*                g_stdout_redirect = nullptr;

    constexpr std::string_view level_tag(logger::Level level)
    {
        switch (level) {
            case logger::Level::Trace: return "TRACE";
            case logger::Level::Debug: return "DEBUG";
            case logger::Level::Info: return "INFO";
            case logger::Level::Warn: return "WARN";
            case logger::Level::Error: return "ERROR";
            default: return "???";
        }
    }

    std::string timestamp()
    {
        auto now = std::chrono::system_clock::now();
        auto time = std::chrono::system_clock::to_time_t(now);
        auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()).count() % 1000;

    std::tm tm{};
    localtime_s(&tm, &time);

    return std::format("{:04d}-{:02d}-{:02d} {:02d}:{:02d}:{:02d}.{:03d}", tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday,
        tm.tm_hour, tm.tm_min, tm.tm_sec, ms);
    }
}

std::string loadedExe() {
    char path[MAX_PATH]{};
    GetModuleFileNameA(nullptr, path, MAX_PATH);
    return std::filesystem::path(path).stem().string();
}

std::filesystem::path dllDirectory() {
    char path[MAX_PATH];
    HMODULE hDll = nullptr;
    GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
        reinterpret_cast<LPCSTR>(&logger::init), &hDll);

    GetModuleFileNameA(hDll, path, MAX_PATH);
    return std::filesystem::path(path).parent_path();
}

namespace logger {
    bool init(Level level) {
        std::lock_guard lock(g_mutex);

        if (g_initialized)
            return true;

        g_level.store(level, std::memory_order::relaxed);

        #ifndef NDEBUG
        if (AllocConsole()) {
            SetConsoleTitleA("Lowkey cooked debug console");
            freopen_s(&g_stdout_redirect, "CONOUT$", "w", stdout);
            g_console = (g_stdout_redirect != nullptr);
        }
        #endif

        auto logPath = dllDirectory() / (loadedExe() + "-DX9toEx.log");
        g_file.open(logPath, std::ios::out | std::ios::app);

        g_initialized = true;

        auto header = std::format("D3D9toEx started at {}", timestamp());
        if (g_console)
        {
            std::cout << "\n" << header << "\n\n";
        }
        if (g_file.is_open())
        {
            g_file << "\n================================================================\n"
                   << "  " << header << "\n"
                   << "================================================================\n"
                   << std::flush;
        }

        return true;
    }

    void shutdown() {
        std::lock_guard lock(g_mutex);
        if (!g_initialized) return;

        //write final entry before closing
        if (g_file.is_open()) {
            auto line = std::format("[{}] [INFO ] Session ended\n", timestamp());
            g_file << line << std::flush;
            g_file.close();
        }

        if (g_stdout_redirect) {
            fclose(g_stdout_redirect);
            g_stdout_redirect = nullptr;
        }
        if (g_console) {
            FreeConsole();
            g_console = false;
        }

        g_initialized = false;
    }

    void set_level(Level level) {
        g_level.store(level, std::memory_order_relaxed);
    }

    namespace detail {

        bool check(Level level) {
            return level >= g_level.load(std::memory_order_relaxed);
        }

        void write(Level level, std::string_view msg, std::source_location loc) {
            auto file = std::filesystem::path(loc.file_name()).filename().string();
            auto line = std::format("[{}] [{}] [{}:{}] {}\n",
                timestamp(), level_tag(level), file, loc.line(), msg);

            std::lock_guard lock(g_mutex);
            if (!g_initialized) return;

            if (g_console) {
                std::cout << line;
                std::cout.flush();
            }

            if (g_file.is_open()) {
                g_file << line << std::flush;
            }
        }

    } // namespace detail
} // namespace log
