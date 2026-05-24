#pragma once

#include <format>
#include <source_location>
#include <string_view>

namespace logger {

    enum class Level {Trace, Debug, Info, Warn, Error};

    bool init(Level level = Level::Info);
    void shutdown();
    void setLevel(Level level);

    namespace detail {
        void write(Level level, std::string_view msg, std::source_location loc);
        bool check(Level level);
    }


    //log usage example
    //   log::info("hooked vtable index {}", idx);
    //   log::warn("something went wrong");

    template<typename... Args>
    struct trace
    {
        trace(std::format_string<Args...> fmt, Args&&... args,
            std::source_location loc = std::source_location::current())
        {
            if (detail::check(Level::Trace))
                detail::write(Level::Trace, std::format(fmt, std::forward<Args>(args)...), loc);
        }
    };
    template<typename... Args>trace(std::format_string<Args...>, Args&&...) -> trace<Args...>;

    template<typename... Args>
    struct debug
    {
        debug(std::format_string<Args...> fmt, Args&&... args,
            std::source_location loc = std::source_location::current())
        {
            if (detail::check(Level::Debug))
                detail::write(Level::Debug, std::format(fmt, std::forward<Args>(args)...), loc);
        }
    };
    template<typename... Args>debug(std::format_string<Args...>, Args&&...) -> debug<Args...>;

    template<typename... Args>
    struct info
    {
        info(std::format_string<Args...> fmt, Args&&... args,
            std::source_location loc = std::source_location::current())
        {
            if (detail::check(Level::Info))
                detail::write(Level::Info, std::format(fmt, std::forward<Args>(args)...), loc);
        }
    };
    template<typename... Args>info(std::format_string<Args...>, Args&&...) -> info<Args...>;

    template<typename... Args>
    struct warn
    {
        warn(std::format_string<Args...> fmt, Args&&... args,
            std::source_location loc = std::source_location::current())
        {
            if (detail::check(Level::Warn))
                detail::write(Level::Warn, std::format(fmt, std::forward<Args>(args)...), loc);
        }
    };
    template<typename... Args>warn(std::format_string<Args...>, Args&&...) -> warn<Args...>;

    template<typename... Args>
    struct error
    {
        error(std::format_string<Args...> fmt, Args&&... args,
            std::source_location loc = std::source_location::current())
        {
            if (detail::check(Level::Error))
                detail::write(Level::Error, std::format(fmt, std::forward<Args>(args)...), loc);
        }
    };
    template<typename... Args>error(std::format_string<Args...>, Args&&...) -> error<Args...>;
}