#pragma once

namespace KDrone
{
struct KDroneStatus;

// 대시보드의 내용. 요청을 보고 페이지, 상태 JSON, 터미널에 친 명령의 답으로 답한다.
class KDashboard final
{
public:
    KDashboard() = delete;

    // inFileServer는 OTA 화면이 버전 목록을 읽을 Pi5-FileServer 주소다.
    [[nodiscard]] static std::string MakeResponse(const std::string_view inRequest, const KDroneStatus &inStatus,
                                                  const std::string &inFileServer);
};
} // namespace KDrone
