#pragma once

#include <spdlog/common.h>

/* STM·ESP·C++·Python 프로젝트와 같은 이름과 % 서식을 쓴다. 호출한 파일·줄 번호를 남기려고 함수 대신 매크로로 만든다. */
#define KLOG_ERROR(...) KDrone::WriteLog(spdlog::level::err, __FILE__, __LINE__, __func__, __VA_ARGS__)
#define KLOG_WARN(...) KDrone::WriteLog(spdlog::level::warn, __FILE__, __LINE__, __func__, __VA_ARGS__)
#define KLOG_INFO(...) KDrone::WriteLog(spdlog::level::info, __FILE__, __LINE__, __func__, __VA_ARGS__)
#define KLOG_DEBUG(...) KDrone::WriteLog(spdlog::level::debug, __FILE__, __LINE__, __func__, __VA_ARGS__)

namespace KDrone
{
// 직접 부르지 않고 KLOG_*를 쓴다. gnu::format은 서식과 값이 맞지 않으면 컴파일러가 경고하게 한다.
[[gnu::format(printf, 5, 6)]] void WriteLog(const spdlog::level::level_enum level, const char *inFile,
                                            const int line, const char *inFunction, const char *inFormat, ...);

void SetLogLevel(const spdlog::level::level_enum level);
} // namespace KDrone
