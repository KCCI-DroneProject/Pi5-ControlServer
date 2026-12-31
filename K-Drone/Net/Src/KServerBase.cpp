#include "KServerBase.h"

#include "KLogger.h"
#include "KNetworkUtil.h"

namespace KDrone
{
// 종료 요청을 확인하고 Update()를 부르는 주기.
constexpr std::chrono::milliseconds EPOLL_TIMEOUT{200};
constexpr std::size_t MAX_EPOLL_EVENTS = 16;
// 접속을 받지 못했을 때 다시 시도하기까지 쉬는 시간.
constexpr std::chrono::milliseconds ACCEPT_RETRY_DELAY{200};

bool KServerBase::Open()
{
    if (IsOpen())
    {
        KLOG_WARN("[%s] 이미 열려 있습니다.", config.name.c_str());
        return true;
    }

    const std::string openAddress =
        std::format("{} {}:{}", GetProtocolName(config.protocol), config.address, config.port);
    KSocket opened = OpenSocket();
    if (!opened.IsValid())
    {
        KLOG_ERROR("[%s] 열지 못했습니다: %s (%s)", config.name.c_str(), std::strerror(errno), openAddress.c_str());
        return false;
    }

    if (!epoll.Add(opened.GetSocketFd()))
    {
        KLOG_ERROR("[%s] epoll에 등록하지 못했습니다: %s", config.name.c_str(), std::strerror(errno));
        return false;
    }

    serverSocket = std::move(opened);
    OnOpen();
    thread = std::jthread([this](const std::stop_token stopToken) { Run(stopToken); });
    KLOG_INFO("[%s] 열었습니다. (%s)", config.name.c_str(), openAddress.c_str());
    return true;
}

void KServerBase::Close()
{
    // 스레드가 소켓을 쓰므로 끝날 때까지 기다린 뒤 닫는다.
    thread = std::jthread();
    OnClose();
    serverSocket = KSocket();
}

bool KServerBase::SetConfig(const KServerConfig &newConfig)
{
    const KServerConfig oldConfig = config;
    Close();
    config = newConfig;
    if (Open())
    {
        return true;
    }

    config = oldConfig;
    if (!Open())
    {
        KLOG_ERROR("[%s] 이전 설정으로도 열지 못해 꺼져 있습니다.", config.name.c_str());
    }
    return false;
}

KSocket KServerBase::OpenSocket() const
{
    KSocket opened;
    switch (config.protocol)
    {
    case KProtocol::UDP:
        opened = OpenUDP();
        break;
    case KProtocol::TCP:
        opened = OpenTCP();
        break;
    }
    return opened;
}

KSocket KServerBase::OpenUDP() const
{
    sockaddr_in address{};
    if (!KNetworkUtil::ParseAddress(config.address, config.port, address))
    {
        return {};
    }

    // SO_REUSEADDR을 쓰면 다른 프로그램과 같은 포트가 겹쳐 열릴 수 있어 쓰지 않는다.
    KSocket opened(socket(AF_INET, SOCK_DGRAM | SOCK_NONBLOCK | SOCK_CLOEXEC, 0));
    if (!opened.IsValid())
    {
        return {};
    }

    if (bind(opened.GetSocketFd(), reinterpret_cast<const sockaddr *>(&address), sizeof(address)) != 0)
    {
        return {};
    }

    return opened;
}

KSocket KServerBase::OpenTCP() const
{
    sockaddr_in address{};
    if (!KNetworkUtil::ParseAddress(config.address, config.port, address))
    {
        return {};
    }

    KSocket opened(socket(AF_INET, SOCK_STREAM | SOCK_NONBLOCK | SOCK_CLOEXEC, 0));
    if (!opened.IsValid())
    {
        return {};
    }

    // SO_REUSEADDR: 서버를 다시 켤 때 이전 연결이 정리되길 기다리지 않고 바로 포트를 연다.
    if (!KNetworkUtil::SetSocketOption(opened.GetSocketFd(), SOL_SOCKET, SO_REUSEADDR, 1))
    {
        return {};
    }

    if (bind(opened.GetSocketFd(), reinterpret_cast<const sockaddr *>(&address), sizeof(address)) != 0)
    {
        return {};
    }

    if (listen(opened.GetSocketFd(), SOMAXCONN) != 0)
    {
        return {};
    }

    return opened;
}

KSocket KServerBase::AcceptClient()
{
    KSocket accepted(accept4(serverSocket.GetSocketFd(), nullptr, nullptr, SOCK_NONBLOCK | SOCK_CLOEXEC));
    if (!accepted.IsValid())
    {
        if (errno != EAGAIN && errno != EINTR && errno != ECONNABORTED)
        {
            KLOG_WARN("[%s] 접속을 받지 못했습니다: %s", config.name.c_str(), std::strerror(errno));
            // 원인이 사라지지 않으면 epoll이 바로 깨어나므로 쉬지 않고 반복하는 것을 막는다.
            std::this_thread::sleep_for(ACCEPT_RETRY_DELAY);
        }
        return {};
    }

    if (!epoll.Add(accepted.GetSocketFd()))
    {
        KLOG_WARN("[%s] 접속을 등록하지 못했습니다: %s", config.name.c_str(), std::strerror(errno));
        return {};
    }
    return accepted;
}

void KServerBase::Run(const std::stop_token stopToken)
{
    std::array<epoll_event, MAX_EPOLL_EVENTS> events;
    while (!stopToken.stop_requested())
    {
        const int count = epoll.Wait(events, EPOLL_TIMEOUT);
        if (count < 0 && errno != EINTR)
        {
            KLOG_ERROR("[%s] 멈춥니다: %s", config.name.c_str(), std::strerror(errno));
            return;
        }

        for (int index = 0; index < count; ++index)
        {
            OnSocketReady(events[index].data.fd);
        }
        Update();
    }
}
} // namespace KDrone
