#include "logger.hpp"
#include <chrono>
#include <format>
#include <iostream>

Logger* Logger::getInstance() {
    static Logger instance;
    return &instance;
}

void logger_init(const char* filename, int default_level) {
    Logger::getInstance()->init(filename, static_cast<LogLevel>(default_level));
}

void logger_log(int level, const char* message) {
    Logger::getInstance()->log(static_cast<LogLevel>(level), message);
}

void logger_set_level(int level) {
    Logger::getInstance()->setLevel(static_cast<LogLevel>(level));
}

void logger_flush() {
    Logger::getInstance()->flush();
}

void logger_shutdown() {
    Logger::getInstance()->shutdown();
}

void Logger::init(const std::string& filename, LogLevel default_level) {
    if (initialized_) return;
    default_level_ = default_level;
    file_.open(filename, std::ios::app);
    if (!file_.is_open()) {
        std::cerr << "Failed to open log file: " << filename << std::endl;
        return;
    }
    initialized_ = true;
    running_.store(true);
    worker_thread_ = std::thread(&Logger::worker, this);
}

void Logger::log(LogLevel level, const std::string& message) {
    if (!initialized_) return;
    if (level < default_level_) return; // фильтруем по уровню
    {
        std::lock_guard<std::mutex> lock(queue_mutex_);
        queue_.emplace(level, message);
    }
    cv_.notify_one();
}

void Logger::setLevel(LogLevel level) {
    default_level_ = level;
}

void Logger::flush() {
    if (file_.is_open()) {
        file_.flush();
    }
}

void Logger::shutdown() {
    if (!initialized_) return;
    running_.store(false);
    cv_.notify_all();
    if (worker_thread_.joinable()) {
        worker_thread_.join();
    }
    if (file_.is_open()) {
        file_.flush();
        file_.close();
    }
    initialized_ = false;
}

Logger::~Logger() {
    shutdown();
}

void Logger::worker() {
    while (running_.load() || !queue_.empty()) {
        Message msg(LogLevel::DEBUG, ""); // заглушка
        bool has_msg = false;
        {
            std::unique_lock<std::mutex> lock(queue_mutex_);
            cv_.wait(lock, [this]() {
                return !queue_.empty() || !running_.load();
            });
            if (!queue_.empty()) {
                msg = std::move(queue_.front());
                queue_.pop();
                has_msg = true;
            }
        }
        if (has_msg) {
            write(msg);
        }
    }
}

void Logger::write(const Message& msg) {
    if (!file_.is_open()) return;
    auto now = std::chrono::system_clock::now();
    auto time_t = std::chrono::system_clock::to_time_t(now);
    auto local = *std::localtime(&time_t);
    std::string level_str;
    switch (msg.level) {
        case LogLevel::DEBUG: level_str = "DEBUG"; break;
        case LogLevel::INFO:  level_str = "INFO";  break;
        case LogLevel::ERROR: level_str = "ERROR"; break;
        default: level_str = "UNKNOWN"; break;
    }
    std::string formatted = std::format("[{:02}:{:02}:{:02}] [{}] {}",
        local.tm_hour, local.tm_min, local.tm_sec,
        level_str, msg.text);
    try {
        file_ << formatted << std::endl;
        std::cout << formatted << std::endl;
    } catch (...) {
        std::cerr << "Failed to write log message" << std::endl;
    }
}