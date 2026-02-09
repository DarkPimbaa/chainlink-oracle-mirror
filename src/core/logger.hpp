#pragma once

#include <iostream>
#include <iomanip>
#include <sstream>
#include <chrono>
#include <mutex>
#include <string>

namespace chainlink_mirror {

enum class LogLevel {
    DEBUG = 0,
    INFO = 1,
    WARN = 2,
    ERROR = 3
};

class Logger {
public:
    static Logger& instance() {
        static Logger logger;
        return logger;
    }

    void set_level(LogLevel level) {
        level_ = level;
    }

    template<typename... Args>
    void debug(Args&&... args) {
        log(LogLevel::DEBUG, std::forward<Args>(args)...);
    }

    template<typename... Args>
    void info(Args&&... args) {
        log(LogLevel::INFO, std::forward<Args>(args)...);
    }

    template<typename... Args>
    void warn(Args&&... args) {
        log(LogLevel::WARN, std::forward<Args>(args)...);
    }

    template<typename... Args>
    void error(Args&&... args) {
        log(LogLevel::ERROR, std::forward<Args>(args)...);
    }

private:
    Logger() : level_(LogLevel::INFO) {}

    template<typename... Args>
    void log(LogLevel level, Args&&... args) {
        if (level < level_) return;

        std::lock_guard<std::mutex> lock(mutex_);

        auto now = std::chrono::system_clock::now();
        auto time_t_now = std::chrono::system_clock::to_time_t(now);
        auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
            now.time_since_epoch()) % 1000;

        std::ostringstream oss;
        oss << std::put_time(std::localtime(&time_t_now), "%H:%M:%S")
            << '.' << std::setfill('0') << std::setw(3) << ms.count()
            << " [" << level_str(level) << "] ";

        ((oss << args), ...);

        std::cout << oss.str() << std::endl;
    }

    const char* level_str(LogLevel level) {
        switch (level) {
            case LogLevel::DEBUG: return "DEBUG";
            case LogLevel::INFO:  return "INFO ";
            case LogLevel::WARN:  return "WARN ";
            case LogLevel::ERROR: return "ERROR";
            default: return "?????";
        }
    }

    LogLevel level_;
    std::mutex mutex_;
};

#define LOG_DEBUG(...) chainlink_mirror::Logger::instance().debug(__VA_ARGS__)
#define LOG_INFO(...)  chainlink_mirror::Logger::instance().info(__VA_ARGS__)
#define LOG_WARN(...)  chainlink_mirror::Logger::instance().warn(__VA_ARGS__)
#define LOG_ERROR(...) chainlink_mirror::Logger::instance().error(__VA_ARGS__)

}
