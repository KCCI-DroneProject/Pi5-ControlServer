#pragma once

#include "KServer.h"
#include "KSingleton.h"

namespace KDrone
{
struct KDroneStatus final
{
    KProtocol protocol = KProtocol::UDP;
    std::string openAddress; // 닫혀 있으면 빈 문자열
    std::uint64_t packetCount = 0;
    std::uint64_t byteCount = 0;
    std::string lastSender;
    std::chrono::steady_clock::time_point lastReceived;
};

// 드론이 보내는 데이터를 받는 서버. 설정에 따라 UDP나 TCP로 받는다.
class KDroneServer final : public KServer, public KSingleton<KDroneServer>
{
public:
    // 설정만 가져온다. 여는 일은 Open()이 한다.
    [[nodiscard]] bool Init() override;
    void Deinit() override { Close(); }

    // 어느 스레드에서 불러도 된다.
    [[nodiscard]] KDroneStatus GetStatus() const;

private:
    // 서버 스레드가 도는 채로 소멸하지 않도록 닫아야 해서 K_DECLARE_SINGLETON을 쓰지 않는다.
    friend class KSingleton<KDroneServer>;
    KDroneServer() = default;
    ~KDroneServer() override { Close(); }

    void OnOpen() override;
    void OnClose() override;
    void OnSocketReady(const int socketFd) override;

    void OnReceiveUDP();
    void OnConnect();
    void OnReceiveTCP(const int socketFd);
    void AddReceived(const std::size_t size, const std::string &sender);

    KDroneConfig droneConfig;
    std::unordered_map<int, KSocket> clients; // TCP로 접속한 드론. 키는 소켓 번호

    mutable std::mutex statusMutex;
    KDroneStatus status;
};
} // namespace KDrone
