#pragma once

#include "KServer.h"
#include "KSingleton.h"

namespace KDrone
{
// 대시보드를 보여주는 읽기 전용 HTTP 서버. GET만 받고, 요청 하나에 답하면 연결을 끊는다.
class KWebServer final : public KServer, public KSingleton<KWebServer>
{
public:
    // 설정만 가져온다. 여는 일은 Open()이 한다.
    [[nodiscard]] bool Init() override;
    void Deinit() override { Close(); }

private:
    // 서버 스레드가 도는 채로 소멸하지 않도록 닫아야 해서 K_DECLARE_SINGLETON을 쓰지 않는다.
    friend class KSingleton<KWebServer>;
    KWebServer() = default;
    ~KWebServer() override { Close(); }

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

    const std::chrono::steady_clock::time_point startTime = std::chrono::steady_clock::now();
    KWebConfig webConfig;
    std::unordered_map<int, KClient> clients; // 키는 소켓 번호
};
} // namespace KDrone
