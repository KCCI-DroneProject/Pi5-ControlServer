#pragma once

#include "KServer.h"

namespace KDrone
{
class KDroneServer;

// 대시보드를 보여주는 읽기 전용 HTTP 서버. GET만 받고, 요청 하나에 답하면 연결을 끊는다.
class KWebServer final : public KServer
{
public:
    // _droneServer는 상태를 보여줄 서버다. 웹서버보다 오래 살아 있어야 한다.
    explicit KWebServer(const KDroneServer &_droneServer) : KServer("대시보드"), droneServer(_droneServer) {}
    ~KWebServer() override { Close(); }

private:
    struct KClient final
    {
        KSocket socket;
        std::string request;
        std::string response;
        std::size_t sentSize = 0;
        std::chrono::steady_clock::time_point connectedAt;
    };

    void OnClose() override { clients.clear(); }
    void OnSocketReady(const int socketFd) override;
    void Update() override;

    void OnConnect();
    // 연결을 더 유지해야 하면 true, 끊어도 되면 false다.
    [[nodiscard]] bool OnReceive(KClient &client);
    [[nodiscard]] bool SendResponse(KClient &client);
    [[nodiscard]] std::string MakeResponse(const std::string_view request) const;
    [[nodiscard]] std::string MakeStatusJson() const;

    const KDroneServer &droneServer;
    const std::chrono::steady_clock::time_point startTime = std::chrono::steady_clock::now();
    std::unordered_map<int, KClient> clients; // 키는 소켓 번호
};
} // namespace KDrone
