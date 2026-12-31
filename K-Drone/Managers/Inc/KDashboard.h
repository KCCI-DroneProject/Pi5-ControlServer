#pragma once

#include "KNetworkType.h"

namespace KDrone
{
// 읽기 전용 대시보드의 내용. 요청을 보고 페이지나 상태 JSON으로 답한다. GET만 받는다.
class KDashboard final
{
public:
    KDashboard() = delete;

    [[nodiscard]] static std::string MakeResponse(const std::string_view request, const KDroneStatus &status);
};
} // namespace KDrone
