#include "KNetworkManager.h"

#include "KDataManager.h"
#include "KLogger.h"
#include "KNetworkUtil.h"

namespace KDrone
{
namespace
{
// 종료 요청을 확인하는 주기.
constexpr std::chrono::milliseconds EPOLL_TIMEOUT{200};
constexpr std::size_t MAX_EPOLL_EVENTS = 16;
// UDP 패킷 하나에 담을 수 있는 최대 크기.
constexpr std::size_t MAX_DATAGRAM_BYTES = 65507;
} // namespace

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

    switch (config.protocol)
    {
    case KProtocol::UDP:
        receiveThread = std::jthread([this](const std::stop_token stopToken) { Run(stopToken); });
        break;
    case KProtocol::TCP:
        chatServer.Start(serverSocket);
        break;
    }
    return true;
}

void KNetworkManager::CloseServerSocket()
{
    // 두 스레드가 serverSocket을 쓰므로 끝날 때까지 기다린 뒤 닫는다.
    receiveThread = std::jthread();
    chatServer.Stop();
    serverSocket = KSocket();
}

void KNetworkManager::Run(const std::stop_token stopToken)
{
    std::array<epoll_event, MAX_EPOLL_EVENTS> events;
    while (!stopToken.stop_requested())
    {
        const int count = epoll.Wait(events, EPOLL_TIMEOUT);
        if (count < 0 && errno != EINTR)
        {
            KLOG_ERROR("UDP 수신을 멈춥니다: %s", std::strerror(errno));
            return;
        }

        for (int index = 0; index < count; ++index)
        {
            if (events[index].data.fd == serverSocket.GetSocketFd())
            {
                OnReceiveUDP();
            }
        }
    }
}

void KNetworkManager::OnReceiveUDP()
{
    std::array<char, MAX_DATAGRAM_BYTES> buffer;
    sockaddr_in sender{};
    const ssize_t size = serverSocket.ReceiveFrom(buffer, sender);
    if (size < 0)
    {
        if (errno != EAGAIN && errno != EINTR)
        {
            KLOG_WARN("UDP 패킷을 받지 못했습니다: %s", std::strerror(errno));
        }
        return;
    }

    // TODO: 패킷 헤더를 해석해 종류별로 처리. 지금은 크기와 보낸 쪽만 로그로 남긴다.
    KLOG_DEBUG("UDP %zd바이트를 받았습니다. (%s)", size, KNetworkUtil::AddressToString(sender).c_str());
}

bool KNetworkManager::OpenUDP()
{
    sockaddr_in address{};
    if (!KNetworkUtil::ParseAddress(config.address, config.port, address))
    {
        return false;
    }

    // SO_REUSEADDR을 쓰면 다른 프로그램과 같은 포트가 겹쳐 열릴 수 있어 쓰지 않는다.
    KSocket opened(socket(AF_INET, SOCK_DGRAM | SOCK_NONBLOCK | SOCK_CLOEXEC, 0));
    if (!opened.IsValid())
    {
        return false;
    }

    if (bind(opened.GetSocketFd(), reinterpret_cast<const sockaddr *>(&address), sizeof(address)) != 0)
    {
        return false;
    }

    if (!epoll.Add(opened.GetSocketFd()))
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
    if (!opened.IsValid())
    {
        return false;
    }

    // SO_REUSEADDR: 서버를 다시 켤 때 이전 연결이 정리되길 기다리지 않고 바로 포트를 연다.
    const int reuse = 1;
    if (setsockopt(opened.GetSocketFd(), SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse)) != 0)
    {
        return false;
    }

    if (bind(opened.GetSocketFd(), reinterpret_cast<const sockaddr *>(&address), sizeof(address)) != 0)
    {
        return false;
    }

    if (listen(opened.GetSocketFd(), SOMAXCONN) != 0)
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
