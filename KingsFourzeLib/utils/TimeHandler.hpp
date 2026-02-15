#ifndef KINGSFOURZE_LIB_UTILS_TIMEHANDLER_HPP
#define KINGSFOURZE_LIB_UTILS_TIMEHANDLER_HPP

#include <iostream>
#include <chrono>
#include <cstring>

namespace KingsFourzeLib { namespace Utils { namespace TimeHandler {

    std::string GetCurrentTimestamp() {
        char buf[32];
        time_t now = time(0);
        strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", localtime(&now));
        return std::string(buf);
    }

}}}

#endif // KINGSFOURZE_LIB_UTILS_TIMEHANDLER_HPP