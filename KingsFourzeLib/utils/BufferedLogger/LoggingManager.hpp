#ifndef KINGSFOURZELIB_UTILS_BUFFEREDLOGGER_LOGGINGMANAGER_HPP
#define KINGSFOURZELIB_UTILS_BUFFEREDLOGGER_LOGGINGMANAGER_HPP

#include <iostream>
#include <cstring>
#include <atomic>
#include <vector>
#include <memory>
#include <mutex>
#include <thread>

#include "LogBuffer.hpp"
#include "LoggingChannel.hpp"

namespace KingsFourzeLib { namespace Utils { namespace BufferedLogger {

/**
 * The logging manager is responsible for managing the logging channels and printing the log messages from the channels.
 * 
 * It maintains a list of buffers for the channels and a printer thread that continuously checks the buffers for new messages and prints them to the console.
 * 
 * The logging manager also automatically removes and releases the unused buffers when they are no longer referenced by any channel.
 */
class LoggingManager {
private:
    std::mutex mtx_channel_;
    std::atomic_bool running_;
    std::vector<std::shared_ptr<LogBuffer>> channel_buffers_;

    std::thread printer_thread_;

public:
    LoggingManager();
    ~LoggingManager();

    /**
     * Create a logging channel. The channel will be automatically managed by the manager and will be destroyed when nothing references it.
      * @return a unique pointer to the created logging channel.
     */
    LoggingChannelPtr create_channel();

private:
    void printer_process();
};

/* Implementation of LoggingManager methods */

inline LoggingManager::LoggingManager() : running_(true) {
    // start the printer thread
    printer_thread_ = std::thread(&LoggingManager::printer_process, this);
}

inline LoggingManager::~LoggingManager() {
    // stop the printer thread and wait for it to finish
    running_.store(false);
    if (printer_thread_.joinable()) {
        printer_thread_.join();
    }
}

inline LoggingChannelPtr LoggingManager::create_channel() {
    std::unique_lock<std::mutex> lock(mtx_channel_);

    // create a new buffer for the channel and add it to the list
    auto new_buffer = std::make_shared<LogBuffer>();
    channel_buffers_.emplace_back(new_buffer);

    // create a new channel with the buffer and return it
    return std::make_unique<LoggingChannel>(new_buffer);
}

inline void LoggingManager::printer_process() {
    while (running_.load()) {
        {
            std::unique_lock<std::mutex> lock(mtx_channel_);

            // remove the empty unused buffers
            for (int i = 0; i < channel_buffers_.size();) {
                if (channel_buffers_[i].use_count() == 1 && channel_buffers_[i]->empty()) {
                    channel_buffers_.erase(channel_buffers_.begin() + i);
                    continue;
                }
                ++i;
            }

            // iterate all the buffers and print the messages, meanwhile mark the expired buffers
            for (size_t idx = 0; idx < channel_buffers_.size(); ++idx) {
                auto& buffer = channel_buffers_[idx];
                // skip the empty buffer to avoid unnecessary flushing
                if (buffer->empty())
                    continue;

                std::string* message;
                while (message = buffer->peek()) {
                    std::cout << *message << "\n";
                    buffer->pop();
                }
                std::flush(std::cout);
            }
        }

        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
}

}}}

#endif // KINGSFOURZELIB_UTILS_BUFFEREDLOGGER_LOGGINGMANAGER_HPP