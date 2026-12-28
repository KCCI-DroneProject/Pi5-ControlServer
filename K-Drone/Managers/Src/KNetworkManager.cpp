#include "KNetworkManager.h"

#include "KLogger.h"
#include "KNetworkUtil.h"

namespace KDrone
{
bool KNetworkManager::Init()
{
    const bool isTcp = config.protocol == KProtocol::TCP;
    const char *const protocolName = isTcp ? "TCP" : "UDP";
    if (!OpenServerSocket())
    {
        KLOG_ERROR("%s %s:%u를 열지 못했습니다: %s", protocolName, config.address.c_str(),
                   static_cast<unsigned>(config.port), std::strerror(errno));
        return false;
    }
    KLOG_INFO("%s 서버를 열었습니다. (%s:%u)", protocolName, config.address.c_str(),
              static_cast<unsigned>(config.port));

    // shortcut: UDP는 포트만 열고 받은 데이터는 읽지 않는다, 패킷 형식이 정해지면 수신 처리를 추가한다.
    if (isTcp)
    {
        chatServer.Start(serverSocket);
    }
    return true;
}

bool KNetworkManager::OpenServerSocket()
{
    sockaddr_in address{};
    if (!KNetworkUtil::ParseAddress(config.address, config.port, address))
    {
        return false;
    }

    const bool isTcp = config.protocol == KProtocol::TCP;
    KSocket opened(socket(AF_INET, (isTcp ? SOCK_STREAM : SOCK_DGRAM) | SOCK_NONBLOCK | SOCK_CLOEXEC, 0));
    if (!opened.IsValid())
    {
        return false;
    }

    // 서버를 다시 켤 때 이전 연결이 정리되길 기다리지 않고 바로 포트를 연다.
    // UDP에 쓰면 다른 프로그램과 같은 포트가 겹쳐 열릴 수 있어 TCP에만 쓴다.
    const int reuse = 1;
    if (isTcp && setsockopt(opened.GetSocketFd(), SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse)) != 0)
    {
        return false;
    }
    if (bind(opened.GetSocketFd(), reinterpret_cast<const sockaddr *>(&address), sizeof(address)) != 0)
    {
        return false;
    }
    if (isTcp && listen(opened.GetSocketFd(), SOMAXCONN) != 0)
    {
        return false;
    }

    serverSocket = std::move(opened);
    return true;
}

void KNetworkManager::Deinit()
{
    chatServer.Stop();
    serverSocket = KSocket();
}

bool KNetworkManager::SetConfig(const KServerConfig &newConfig)
{
    const KServerConfig oldConfig = config;
    Deinit();
    config = newConfig;
    if (Init())
    {
        return true;
    }

    config = oldConfig;
    if (!Init())
    {
        KLOG_ERROR("이전 설정으로도 서버를 열지 못했습니다. 통신이 꺼져 있습니다.");
    }
    return false;
}
} // namespace KDrone
