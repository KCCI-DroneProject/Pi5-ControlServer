#pragma once

#include "KChatServer.h"
#include "KEpoll.h"
#include "KServerConfig.h"
#include "KSingleton.h"
#include "KSocket.h"

namespace KDrone
{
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

    [[nodiscard]] bool OpenUDP();
    [[nodiscard]] bool OpenTCP();

    // 수신 스레드에서 돈다.
    void Run(const std::stop_token stopToken);
    void OnReceiveUDP();

    KServerConfig config;
    KEpoll epoll;
    KSocket serverSocket;
    KChatServer chatServer;
    std::jthread receiveThread;
};
} // namespace KDrone
