#pragma once

#include <chrono>
#include <cstddef>

namespace KDrone
{

/* System */
// Release 빌드에서는 CMake가 NDEBUG를 정의한다.
#ifdef NDEBUG
constexpr bool K_DEBUG = false;
#else
constexpr bool K_DEBUG = true;
#endif

/* Log */
constexpr const char *LOG_FILE_PATH = "logs/KDrone.log";
constexpr std::size_t LOG_MAX_FILE_BYTES = 5 * 1024 * 1024;

// 현재 파일 외에 보관하는 지난 파일 수. 현재 파일까지 모두 3개다.
constexpr std::size_t LOG_ROTATED_FILE_COUNT = 2;
constexpr std::size_t LOG_QUEUE_SIZE = 8192;
constexpr std::chrono::seconds LOG_FLUSH_PERIOD{1};
} // namespace KDrone
