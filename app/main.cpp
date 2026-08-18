#include "logger.hpp"
#include <iostream>
#include <string>
#include <thread>
#include <atomic>
#include <chrono>
#include <csignal>

std::atomic<bool> running{true};

void signal_handler(int) {
    running = false;
}

int main(int argc, char* argv[]) {
    if (argc < 3) {
        std::cerr << "Usage: " << argv[0] << " <logfile> <default_level> (0=DEBUG, 1=INFO, 2=ERROR)" << std::endl;
        return 1;
    }

    std::string filename = argv[1];
    int default_level = std::stoi(argv[2]);
    if (default_level < 0 || default_level > 2) {
        std::cerr << "Invalid level. Use 0=DEBUG, 1=INFO, 2=ERROR" << std::endl;
        return 1;
    }

    logger_init(filename.c_str(), default_level);
    std::cout << "Logger initialized. Type messages, optionally with level prefix: [DEBUG] [INFO] [ERROR]" << std::endl;
    std::cout << "Example: 'Hello world' or '[ERROR] Something went wrong'" << std::endl;
    std::cout << "Type 'exit' or press Ctrl+C to quit." << std::endl;

    std::signal(SIGINT, signal_handler);

    std::thread input_thread([&]() {
        std::string line;
        while (running) {
            if (!std::getline(std::cin, line)) {
                break;
            }
            if (line == "exit") {
                running = false;
                break;
            }
            LogLevel level = LogLevel::INFO; 
            std::string message = line;
            if (line.rfind("[DEBUG]", 0) == 0) {
                level = LogLevel::DEBUG;
                message = line.substr(7);
            } else if (line.rfind("[INFO]", 0) == 0) {
                level = LogLevel::INFO;
                message = line.substr(6);
            } else if (line.rfind("[ERROR]", 0) == 0) {
                level = LogLevel::ERROR;
                message = line.substr(7);
            }
            logger_log(static_cast<int>(level), message.c_str());
        }
    });

    input_thread.join();

    logger_shutdown();
    std::cout << "Logger stopped." << std::endl;
    return 0;
}