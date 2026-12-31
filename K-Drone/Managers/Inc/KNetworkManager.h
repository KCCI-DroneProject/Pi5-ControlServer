#pragma once

#include "KNetworkType.h"
#include "KSingleton.h"

namespace KDrone
{
// 드론과 브라우저의 통신을 모두 맡는다. 드론과 웹은 각자 자기 스레드에서 돈다.
// 누가 살아 있는지는 KSessionManager에, 받은 데이터의 형식은 KHttp와 KDashboard에 맡긴다.
class KNetworkManager final : public KSingleton<KNetworkManager>
{
public:
    [[nodiscard]] bool Init() override;
    void Deinit() override;

    // 드론 쪽을 열지 못하면 false다. 대시보드는 열지 못해도 계속한다.
    [[nodiscard]] bool Open();
    [[nodiscard]] bool SetDroneConfig(const KServerConfig &inNewConfig);

    // 지금 열려 있는 설정. SetDroneConfig와 겹치지 않게 KCmd가 하나씩 실행하는 명령에서만 부른다.
    [[nodiscard]] const KServerConfig &GetDroneConfig() const { return drone.config; }
    [[nodiscard]] const KServerConfig &GetWebConfig() const { return web.config; }

private:
    K_DECLARE_SINGLETON(KNetworkManager);

    // 결과와 실패한 원인은 로그로 남긴다.
    [[nodiscard]] bool OpenServer(KServerContext &inOutServer);
    void CloseServer(KServerContext &inOutServer);
    void RunDrone(const std::stop_token stopToken);
    void RunWeb(const std::stop_token stopToken);

    void OnConnect(KServerContext &inOutServer);
    void OnReceiveUDP(const KServerContext &inServer);

    [[nodiscard]] bool OnDroneReady(KConnection &inOutConnection);
    [[nodiscard]] bool ProcessStream(KConnection &inOutConnection);
    [[nodiscard]] bool OnWebReady(const KServerContext &inServer, KConnection &inOutConnection);
    [[nodiscard]] static bool SendResponse(const KServerContext &inServer, KConnection &inOutConnection);

    void AddDroneData(const std::size_t size, const std::string &inSender);

    // 드론 스레드가 쓰고 웹 스레드가 읽으므로 mutex를 잡고 쓴다.
    std::mutex mutex;
    KDroneStatus droneStatus;

    // 스레드가 위의 값을 쓰므로 먼저 없어지도록 뒤에 둔다.
    KServerContext drone{KSessionType::DRONE};
    KServerContext web{KSessionType::WEB};
};
} // namespace KDrone
