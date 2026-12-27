#pragma once

// KLOG_DEBUG도 컴파일되게 한다. 실제 출력 여부는 KLogger가 빌드 종류에 따라 정한다. spdlog보다 먼저 정의해야 적용된다.
#define SPDLOG_ACTIVE_LEVEL SPDLOG_LEVEL_DEBUG
#include <spdlog/spdlog.h>

/* STM·ESP·C++·Python 프로젝트와 같은 이름을 쓴다. 호출한 파일·줄 번호를 남기려고 함수 대신 매크로로 만든다. */
#define KLOG_ERROR(...) SPDLOG_ERROR(__VA_ARGS__)
#define KLOG_WARN(...) SPDLOG_WARN(__VA_ARGS__)
#define KLOG_INFO(...) SPDLOG_INFO(__VA_ARGS__)
#define KLOG_DEBUG(...) SPDLOG_DEBUG(__VA_ARGS__)

namespace KDrone
{
// 프로그램 전체에 하나만 있고, main 전에 만들어져 main이 끝난 뒤 남은 로그를 쓰고 정리된다.
// 정리된 뒤에는 KLOG_*를 쓸 수 없으므로 다른 전역 객체의 소멸자에서는 로그를 남기지 않는다.
class KLogger final
{
public:
    KLogger(const KLogger &) = delete;
    KLogger &operator=(const KLogger &) = delete;

private:
    KLogger();
    ~KLogger();

    static const KLogger logger;
};

inline const KLogger KLogger::logger;
} // namespace KDrone
