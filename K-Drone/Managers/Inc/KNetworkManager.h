#pragma once

#include "KChatServer.h"
#include "KDefine.h"
#include "KSingleton.h"
#include "KSocket.h"

namespace KDrone
{
enum class KProtocol
{
    UDP,
    TCP,
};

struct KServerConfig final
{
    KProtocol protocol = KProtocol::UDP;
    std::string address = SERVER_ADDRESS;
    std::uint16_t port = SERVER_PORT;
};

// 서버 설정을 갖고 통신을 켜고 끈다. 락이 없으므로 콘솔이 켜져 있는 동안에는 콘솔 스레드에서만 부른다.
class KNetworkManager final : public KSingleton<KNetworkManager>
{
public:
    [[nodiscard]] bool Init() override;
    void Deinit() override;

    // config대로 서버를 열고 결과를 로그로 남긴다. Init()은 서버를 열지 않으므로 따로 부른다.
    [[nodiscard]] bool OpenServerSocket();
    void CloseServerSocket();

    [[nodiscard]] bool SetConfig(const KServerConfig &newConfig);
    [[nodiscard]] const KServerConfig &GetConfig() const { return config; }

    [[nodiscard]] KChatServer &GetChatServer() { return chatServer; }

private:
    K_DECLARE_SINGLETON(KNetworkManager);

    // 실패하면 false이고 원인은 errno에 남는다.
    [[nodiscard]] bool OpenUDP();
    [[nodiscard]] bool OpenTCP();

    KServerConfig config;
    KSocket serverSocket;
    // serverSocket을 빌려 쓰므로 먼저 소멸하도록 뒤에 둔다.
    KChatServer chatServer;
};
} // namespace KDrone
