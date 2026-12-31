#pragma once

#include "KEpoll.h"
#include "KNetworkType.h"
#include "KSingleton.h"
#include "KSocket.h"

namespace KDrone
{
// 드론과 브라우저의 통신을 모두 맡는다. 드론과 웹은 각자 자기 스레드에서 돌고, 누가 언제 왔는지는 한곳에 모은다.
// 받은 데이터의 형식은 여기서 다루지 않는다. (웹은 KHttp와 KDashboard)
class KNetworkManager final : public KSingleton<KNetworkManager>
{
public:
    // 설정만 가져온다. 여는 일은 Open()이 한다.
    [[nodiscard]] bool Init() override;
    void Deinit() override;

    // 드론 쪽을 열지 못하면 false다. 대시보드는 열지 못해도 계속한다.
    [[nodiscard]] bool Open();
    // 드론 쪽을 새 설정으로 다시 연다. 실패하면 이전 설정으로 되돌리고 false다.
    [[nodiscard]] bool SetDroneConfig(const KServerConfig &newConfig);

    // 지금 열려 있는 설정. 설정을 바꾸는 메인 스레드에서만 부른다.
    [[nodiscard]] const KServerConfig &GetDroneConfig() const { return drone.config; }
    [[nodiscard]] const KServerConfig &GetWebConfig() const { return web.config; }

    // 최근 1분 안에 데이터를 보낸 상대. 어느 스레드에서 불러도 된다.
    [[nodiscard]] std::vector<KClientInfo> GetClients();

private:
    K_DECLARE_SINGLETON(KNetworkManager);

    // TCP 접속 하나.
    struct KConnection final
    {
        KSocket socket;
        std::string received; // 아직 처리하지 않은 데이터
        std::string sending;
        std::size_t sentSize = 0;
        std::chrono::steady_clock::time_point connectedAt;
    };

    // 드론이나 웹 한쪽이 쓰는 것. 도는 동안 config를 뺀 나머지는 자기 스레드만 건드린다.
    struct KChannel final
    {
        explicit KChannel(const KClientType _type) : type(_type) {}

        const KClientType type;
        KServerConfig config;
        KEpoll epoll;
        KSocket socket;
        std::unordered_map<int, KConnection> connections; // 키는 소켓 번호
        std::jthread thread;                              // 위의 것들보다 먼저 끝나도록 마지막에 둔다.
    };

    // 결과와 실패한 원인은 로그로 남긴다.
    [[nodiscard]] bool OpenChannel(KChannel &channel);
    void CloseChannel(KChannel &channel);
    void Run(KChannel &channel, const std::stop_token stopToken);

    void OnConnect(KChannel &channel);
    void OnReceiveUDP(const KChannel &channel);
    // 연결을 더 유지해야 하면 true, 끊어도 되면 false다.
    [[nodiscard]] bool OnDroneReady(const KConnection &connection);
    [[nodiscard]] bool OnWebReady(const KChannel &channel, KConnection &connection);
    [[nodiscard]] static bool SendResponse(const KChannel &channel, KConnection &connection);

    void AddDroneData(const std::size_t size, const std::string &sender);
    void AddClient(const KClientType type, const std::string &address);
    void RemoveOldClients();

    // 두 스레드와 콘솔이 함께 쓰는 값. mutex를 잡고 쓴다.
    std::mutex mutex;
    std::unordered_map<std::string, KClientInfo> clients; // 키는 주소
    KDroneStatus droneStatus;

    // 스레드가 위의 값을 쓰므로 먼저 없어지도록 뒤에 둔다.
    KChannel drone{KClientType::DRONE};
    KChannel web{KClientType::WEB};
};
} // namespace KDrone
