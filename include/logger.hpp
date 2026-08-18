#ifndef LOGGER_HPP
#define LOGGER_HPP

#include <string>
#include <atomic>
#include <queue>
#include <mutex>
#include <condition_variable>
#include <thread>
#include <fstream>
#include <chrono>
#include <format>
#include <iostream>

enum class LogLevel {
    DEBUG,
    INFO,
    ERROR
};

#ifdef __cplusplus
extern "C" {
#endif

void logger_init(const char* filename, int default_level);
void logger_log(int level, const char* message);
void logger_set_level(int level);
void logger_flush();
void logger_shutdown();

#ifdef __cplusplus
}
#endif

class Logger {
public:
    static Logger* getInstance();
    void init(const std::string& filename, LogLevel default_level);
    void log(LogLevel level, const std::string& message);
    void setLevel(LogLevel level);
    void flush();
    void shutdown();
    ~Logger();

private:
    Logger() = default;
    Logger(const Logger&) = delete;
    Logger& operator=(const Logger&) = delete;

    struct Message {
        LogLevel level;
        std::string text;
        std::chrono::system_clock::time_point timestamp;
        Message(LogLevel lvl, std::string msg)
            : level(lvl), text(std::move(msg)), timestamp(std::chrono::system_clock::now()) {}
    };

    void worker();
    void write(const Message& msg);

    std::atomic<bool> running_{true};
    std::thread worker_thread_;
    std::queue<Message> queue_;
    std::mutex queue_mutex_;
    std::condition_variable cv_;
    std::ofstream file_;
    LogLevel default_level_ = LogLevel::INFO;
    bool initialized_ = false;
};

#endif