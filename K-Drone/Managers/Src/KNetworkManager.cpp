#include "KNetworkManager.h"

#include "KDataManager.h"
#include "KLogger.h"
#include "KNetworkUtil.h"

namespace KDrone
{
bool KNetworkManager::Init()
{
    config = KDataManager::GetInstance().GetServerConfig();
    return true;
}

void KNetworkManager::Deinit()
{
    CloseServerSocket();
}

bool KNetworkManager::OpenServerSocket()
{
    if (serverSocket.IsValid())
    {
        KLOG_WARN("서버가 이미 열려 있습니다.");
        return true;
    }

    bool isOpened = false;
    const char *protocolName = "";
    switch (config.protocol)
    {
    case KProtocol::UDP:
        protocolName = "UDP";
        isOpened = OpenUDP();
        break;
    case KProtocol::TCP:
        protocolName = "TCP";
        isOpened = OpenTCP();
        break;
    }

    if (!isOpened)
    {
        KLOG_ERROR("%s %s:%u를 열지 못했습니다: %s", protocolName, config.address.c_str(),
                   static_cast<unsigned>(config.port), std::strerror(errno));
        return false;
    }
    KLOG_INFO("%s 서버를 열었습니다. (%s:%u)", protocolName, config.address.c_str(),
              static_cast<unsigned>(config.port));

    if (config.protocol == KProtocol::TCP)
    {
        chatServer.Start(serverSocket);
    }
    return true;
}

void KNetworkManager::CloseServerSocket()
{
    // 챗서버가 serverSocket을 빌려 쓰므로 먼저 멈춘다.
    chatServer.Stop();
    serverSocket = KSocket();
}

// TODO: 패킷 형식이 정해지면 수신 처리 추가. 지금은 포트만 열고 받은 데이터를 읽지 않는다.
bool KNetworkManager::OpenUDP()
{
    sockaddr_in address{};
    if (!KNetworkUtil::ParseAddress(config.address, config.port, address))
    {
        return false;
    }

    // SO_REUSEADDR을 쓰면 다른 프로그램과 같은 포트가 겹쳐 열릴 수 있어 쓰지 않는다.
    KSocket opened(socket(AF_INET, SOCK_DGRAM | SOCK_NONBLOCK | SOCK_CLOEXEC, 0));
    if (!opened.IsValid() ||
        bind(opened.GetSocketFd(), reinterpret_cast<const sockaddr *>(&address), sizeof(address)) != 0)
    {
        return false;
    }

    serverSocket = std::move(opened);
    return true;
}

bool KNetworkManager::OpenTCP()
{
    sockaddr_in address{};
    if (!KNetworkUtil::ParseAddress(config.address, config.port, address))
    {
        return false;
    }

    KSocket opened(socket(AF_INET, SOCK_STREAM | SOCK_NONBLOCK | SOCK_CLOEXEC, 0));
    // SO_REUSEADDR: 서버를 다시 켤 때 이전 연결이 정리되길 기다리지 않고 바로 포트를 연다.
    const int reuse = 1;
    if (!opened.IsValid() ||
        setsockopt(opened.GetSocketFd(), SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse)) != 0 ||
        bind(opened.GetSocketFd(), reinterpret_cast<const sockaddr *>(&address), sizeof(address)) != 0 ||
        listen(opened.GetSocketFd(), SOMAXCONN) != 0)
    {
        return false;
    }

    serverSocket = std::move(opened);
    return true;
}

bool KNetworkManager::SetConfig(const KServerConfig &newConfig)
{
    const KServerConfig oldConfig = config;
    CloseServerSocket();
    config = newConfig;
    if (OpenServerSocket())
    {
        return true;
    }

    config = oldConfig;
    if (!OpenServerSocket())
    {
        KLOG_ERROR("이전 설정으로도 서버를 열지 못했습니다. 통신이 꺼져 있습니다.");
    }
    return false;
}
} // namespace KDrone
