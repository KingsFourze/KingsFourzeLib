#ifndef KINGSFOURZELIB_UTILS_BUFFEREDLOGGER_LOGBUFFER_HPP
#define KINGSFOURZELIB_UTILS_BUFFEREDLOGGER_LOGBUFFER_HPP

#include <iostream>
#include <cstring>

#include "../../collections/RingBuffer.hpp"

namespace KingsFourzeLib { namespace Utils { namespace BufferedLogger {

typedef Collections::RingBuffer<std::string, 64> LogBuffer;

}}}

#endif // KINGSFOURZELIB_UTILS_BUFFEREDLOGGER_LOGBUFFER_HPP