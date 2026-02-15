#ifndef KINGSFOURZELIB_UTILS_BUFFEREDLOGGER_LOGGINGCHANNEL_HPP
#define KINGSFOURZELIB_UTILS_BUFFEREDLOGGER_LOGGINGCHANNEL_HPP

#include <iostream>
#include <cstring>
#include <atomic>
#include <vector>
#include <memory>
#include <mutex>
#include <thread>

#include "LogBuffer.hpp"
#include "../TimeHandler.hpp"

namespace KingsFourzeLib { namespace Utils { namespace BufferedLogger {

class LoggingChannel {
private:
    std::shared_ptr<LogBuffer> buffer_;

public:
    LoggingChannel(std::shared_ptr<LogBuffer>& buffer);

    void debug(const std::string& message);
    void info(const std::string& message);
    void warning(const std::string& message);
    void error(const std::string& message);
};

/* Definition of LoggingChannelPtr */

typedef std::unique_ptr<LoggingChannel> LoggingChannelPtr;

/* Implementation of LoggingChannel methods */

inline LoggingChannel::LoggingChannel(std::shared_ptr<LogBuffer>& buffer) : buffer_(buffer) {}

__always_inline void LoggingChannel::debug(const std::string& message) {
    std::string timestamp = TimeHandler::GetCurrentTimestamp();
    buffer_->emplace(timestamp + " | DEBUG   | " + message);
}

__always_inline void LoggingChannel::info(const std::string& message) {
    std::string timestamp = TimeHandler::GetCurrentTimestamp();
    buffer_->emplace(timestamp + " | INFO    | " + message);
}

__always_inline void LoggingChannel::warning(const std::string& message) {
    std::string timestamp = TimeHandler::GetCurrentTimestamp();
    buffer_->emplace(timestamp + " | WARNING | " + message);
}

__always_inline void LoggingChannel::error(const std::string& message) {
    std::string timestamp = TimeHandler::GetCurrentTimestamp();
    buffer_->emplace(timestamp + " | ERROR   | " + message);
}

}}}

#endif // KINGSFOURZELIB_UTILS_BUFFEREDLOGGER_LOGGINGCHANNEL_HPP