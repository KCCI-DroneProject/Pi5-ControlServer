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
// 소멸한 뒤에는 KLOG_*를 쓸 수 없으므로 main에서 가장 먼저 만든다.
class KLogger final
{
public:
    KLogger();
    ~KLogger();
    KLogger(const KLogger &) = delete;
    KLogger &operator=(const KLogger &) = delete;
};
} // namespace KDrone
