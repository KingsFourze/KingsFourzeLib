#include <iostream>

#include <KingsFourzeLib/KingsFourzeLib.hpp>

using namespace KingsFourzeLib::Utils::BufferedLogger;

int main() {
    LoggingManager logger_manager;

    // create a logging channel and print some messages
    auto channel = logger_manager.create_channel();

    channel->debug("This is a debug message.");
    channel->info("This is an info message.");
    channel->warning("This is a warning message.");
    channel->error("This is an error message.");

    // sleep for a while to let the printer thread print the messages
    std::this_thread::sleep_for(std::chrono::seconds(1));

    return EXIT_SUCCESS;
}