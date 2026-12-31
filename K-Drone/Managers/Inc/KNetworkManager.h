#pragma once

#include "KDroneServer.h"
#include "KSingleton.h"
#include "KWebServer.h"

namespace KDrone
{
enum class KClientType
{
    DRONE,
    WEB,
};

struct KClientInfo final
{
    KClientType type = KClientType::DRONE;
    std::string address;
    std::chrono::steady_clock::time_point lastReceived;
};

// 드론 서버와 웹 서버를 켜고 끄고, 누가 언제 왔는지 한곳에 모은다. 서버는 각자 자기 스레드에서 돈다.
class KNetworkManager final : public KSingleton<KNetworkManager>
{
public:
    // 설정만 가져온다. 여는 일은 Open()이 한다.
    [[nodiscard]] bool Init() override;
    void Deinit() override;

    // 드론 서버를 열지 못하면 false다. 대시보드는 열지 못해도 계속한다.
    [[nodiscard]] bool Open();
    // 드론 서버를 새 설정으로 다시 연다. 실패하면 이전 설정으로 되돌리고 false다.
    [[nodiscard]] bool SetDroneConfig(const KServerConfig &newConfig) { return droneServer.SetConfig(newConfig); }

    [[nodiscard]] const KDroneServer &GetDroneServer() const { return droneServer; }
    [[nodiscard]] const KWebServer &GetWebServer() const { return webServer; }

    // 서버가 데이터를 받을 때마다 자기 스레드에서 부른다. 처음 온 주소면 목록에 넣는다.
    void OnReceived(const KClientType type, const std::string &address);
    // 최근 1분 안에 데이터를 보낸 상대. 어느 스레드에서 불러도 된다.
    [[nodiscard]] std::vector<KClientInfo> GetClients();

private:
    K_DECLARE_SINGLETON(KNetworkManager);

    // clientsMutex를 잡고 부른다.
    void RemoveOldClients();

    std::mutex clientsMutex;
    std::unordered_map<std::string, KClientInfo> clients; // 키는 주소

    // 나중에 선언한 것부터 없어진다. 웹 서버는 드론 서버를, 두 서버는 위의 목록을 쓰므로 순서를 바꾸지 않는다.
    KDroneServer droneServer;
    KWebServer webServer;
};
} // namespace KDrone
