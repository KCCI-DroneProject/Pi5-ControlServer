#include "KNetworkManager.h"

#include "KConfig.h"
#include "KDashboard.h"
#include "KHttp.h"
#include "KLogger.h"
#include "KNetworkUtil.h"

namespace KDrone
{
// 종료 요청과 오래된 웹 연결을 확인하는 주기.
constexpr std::chrono::milliseconds EPOLL_TIMEOUT{200};
constexpr std::size_t MAX_EPOLL_EVENTS = 16;
// 접속을 받지 못했을 때 다시 시도하기까지 쉬는 시간.
constexpr std::chrono::milliseconds ACCEPT_RETRY_DELAY{200};

// UDP 패킷 하나에 담을 수 있는 최대 크기.
constexpr std::size_t MAX_DATAGRAM_BYTES = 65507;
constexpr std::size_t DRONE_BUFFER_BYTES = 65536;
constexpr std::size_t WEB_BUFFER_BYTES = 1024;
constexpr std::size_t MAX_REQUEST_BYTES = 8192;

// 끊긴 상대도 한동안 보이도록 이 시간이 지난 뒤에 목록에서 뺀다.
constexpr std::chrono::minutes CLIENT_KEEP_TIME{1};
// UDP는 보낸 쪽 주소를 속일 수 있어 목록이 끝없이 늘지 않게 막는다.
constexpr std::size_t MAX_CLIENT_INFOS = 256;

// 상대의 전원이 꺼지는 등 끊겼다는 신호 없이 사라진 연결을 운영체제가 찾아 끊게 한다.
static bool SetKeepalive(const int socketFd)
{
    const KDroneConfig &config = KConfig::GetInstance().GetDroneConfig();
    const int idleSeconds = static_cast<int>(config.keepaliveIdle.count());
    const int intervalSeconds = static_cast<int>(config.keepaliveInterval.count());
    const bool isSet = KNetworkUtil::SetSocketOption(socketFd, SOL_SOCKET, SO_KEEPALIVE, 1) &&
                       KNetworkUtil::SetSocketOption(socketFd, IPPROTO_TCP, TCP_KEEPIDLE, idleSeconds) &&
                       KNetworkUtil::SetSocketOption(socketFd, IPPROTO_TCP, TCP_KEEPINTVL, intervalSeconds) &&
                       KNetworkUtil::SetSocketOption(socketFd, IPPROTO_TCP, TCP_KEEPCNT, config.keepaliveCount);
    return isSet;
}

bool KNetworkManager::Init()
{
    drone.config = KConfig::GetInstance().GetDroneConfig().server;
    web.config = KConfig::GetInstance().GetWebConfig().server;
    return true;
}

void KNetworkManager::Deinit()
{
    CloseChannel(web);
    CloseChannel(drone);
}

bool KNetworkManager::Open()
{
    if (!OpenChannel(drone))
    {
        return false;
    }

    if (!OpenChannel(web))
    {
        KLOG_WARN("대시보드 없이 계속합니다.");
    }
    return true;
}

bool KNetworkManager::SetDroneConfig(const KServerConfig &newConfig)
{
    const KServerConfig oldConfig = drone.config;
    CloseChannel(drone);
    drone.config = newConfig;
    if (OpenChannel(drone))
    {
        return true;
    }

    drone.config = oldConfig;
    if (!OpenChannel(drone))
    {
        KLOG_ERROR("[%s] 이전 설정으로도 열지 못해 꺼져 있습니다.", drone.config.name.c_str());
    }
    return false;
}

std::vector<KClientInfo> KNetworkManager::GetClients()
{
    std::vector<KClientInfo> infos;
    {
        std::scoped_lock lock(mutex);
        RemoveOldClients();
        for (const auto &[address, info] : clients)
        {
            infos.push_back(info);
        }
    }
    std::ranges::sort(infos, {}, [](const KClientInfo &info) { return std::tie(info.type, info.address); });
    return infos;
}

bool KNetworkManager::OpenChannel(KChannel &channel)
{
    const KServerConfig &config = channel.config;
    const std::string address = std::format("{}:{}", config.address, config.port);
    KSocket opened = KSocket::Open(config);
    if (!opened.IsValid() || !channel.epoll.Add(opened.GetSocketFd()))
    {
        KLOG_ERROR("[%s] 열지 못했습니다: %s (%s %s)", config.name.c_str(), std::strerror(errno),
                   GetProtocolName(config.protocol), address.c_str());
        return false;
    }

    if (channel.type == KClientType::DRONE)
    {
        std::scoped_lock lock(mutex);
        droneStatus.protocol = config.protocol;
        droneStatus.openAddress = address;
    }

    channel.socket = std::move(opened);
    channel.thread = std::jthread([this, &channel](const std::stop_token stopToken) { Run(channel, stopToken); });
    KLOG_INFO("[%s] 열었습니다. (%s %s)", config.name.c_str(), GetProtocolName(config.protocol), address.c_str());
    return true;
}

void KNetworkManager::CloseChannel(KChannel &channel)
{
    // 스레드가 소켓을 쓰므로 끝날 때까지 기다린 뒤 닫는다.
    channel.thread = std::jthread();
    channel.connections.clear();
    channel.socket = KSocket();

    if (channel.type == KClientType::DRONE)
    {
        std::scoped_lock lock(mutex);
        droneStatus.openAddress.clear();
    }
}

void KNetworkManager::Run(KChannel &channel, const std::stop_token stopToken)
{
    std::array<epoll_event, MAX_EPOLL_EVENTS> events;
    while (!stopToken.stop_requested())
    {
        const int count = channel.epoll.Wait(events, EPOLL_TIMEOUT);
        if (count < 0 && errno != EINTR)
        {
            KLOG_ERROR("[%s] 멈춥니다: %s", channel.config.name.c_str(), std::strerror(errno));
            return;
        }

        for (int index = 0; index < count; ++index)
        {
            const int socketFd = events[index].data.fd;
            if (socketFd != channel.socket.GetSocketFd())
            {
                KConnection &connection = channel.connections.at(socketFd);
                const bool isConnected =
                    channel.type == KClientType::DRONE ? OnDroneReady(connection) : OnWebReady(channel, connection);
                if (!isConnected)
                {
                    channel.connections.erase(socketFd);
                }
            }
            else if (channel.config.protocol == KProtocol::UDP)
            {
                OnReceiveUDP(channel);
            }
            else
            {
                OnConnect(channel);
            }
        }

        if (channel.type == KClientType::WEB)
        {
            // 시간 안에 요청을 끝내지 않은 연결을 끊는다.
            const std::chrono::steady_clock::time_point now = std::chrono::steady_clock::now();
            const std::chrono::seconds timeout = KConfig::GetInstance().GetWebConfig().clientTimeout;
            std::erase_if(channel.connections,
                          [now, timeout](const auto &item) { return now - item.second.connectedAt >= timeout; });
        }
    }
}

void KNetworkManager::OnConnect(KChannel &channel)
{
    const char *const name = channel.config.name.c_str();
    KSocket accepted = channel.socket.Accept();
    if (!accepted.IsValid())
    {
        if (errno != EAGAIN && errno != EINTR && errno != ECONNABORTED)
        {
            KLOG_WARN("[%s] 접속을 받지 못했습니다: %s", name, std::strerror(errno));
            // 원인이 사라지지 않으면 epoll이 바로 깨어나므로 쉬지 않고 반복하는 것을 막는다.
            std::this_thread::sleep_for(ACCEPT_RETRY_DELAY);
        }
        return;
    }

    // 브라우저는 요청마다 새로 접속하므로 접속 로그는 드론만 남긴다.
    const bool isDrone = channel.type == KClientType::DRONE;
    const std::string address = accepted.GetPeerAddress();
    const std::size_t maxClients = isDrone ? KConfig::GetInstance().GetDroneConfig().maxClients
                                           : KConfig::GetInstance().GetWebConfig().maxClients;
    if (channel.connections.size() >= maxClients)
    {
        if (isDrone)
        {
            KLOG_WARN("[%s] 접속이 너무 많아 거절했습니다: %s", name, address.c_str());
        }
        return;
    }

    const int socketFd = accepted.GetSocketFd();
    if ((isDrone && !SetKeepalive(socketFd)) || !channel.epoll.Add(socketFd))
    {
        KLOG_WARN("[%s] 접속을 설정하지 못해 끊습니다: %s (%s)", name, address.c_str(), std::strerror(errno));
        return;
    }

    KConnection &connection = channel.connections[socketFd];
    connection.socket = std::move(accepted);
    connection.connectedAt = std::chrono::steady_clock::now();
    if (isDrone)
    {
        KLOG_INFO("[%s] 접속했습니다: %s", name, address.c_str());
    }
}

void KNetworkManager::OnReceiveUDP(const KChannel &channel)
{
    std::array<char, MAX_DATAGRAM_BYTES> buffer;
    sockaddr_in sender{};
    const ssize_t size = channel.socket.ReceiveFrom(buffer, sender);
    if (size < 0)
    {
        if (errno != EAGAIN && errno != EINTR)
        {
            KLOG_WARN("UDP 패킷을 받지 못했습니다: %s", std::strerror(errno));
        }
        return;
    }
    AddDroneData(static_cast<std::size_t>(size), KNetworkUtil::AddressToString(sender));
}

bool KNetworkManager::OnDroneReady(const KConnection &connection)
{
    std::array<char, DRONE_BUFFER_BYTES> buffer;
    const ssize_t size = connection.socket.Receive(buffer);
    if (size > 0)
    {
        AddDroneData(static_cast<std::size_t>(size), connection.socket.GetPeerAddress());
        return true;
    }

    if (size < 0 && (errno == EAGAIN || errno == EINTR))
    {
        return true;
    }

    KLOG_INFO("TCP 연결이 끝났습니다. (%s)", size == 0 ? "상대가 끊음" : std::strerror(errno));
    return false;
}

bool KNetworkManager::OnWebReady(const KChannel &channel, KConnection &connection)
{
    if (!connection.sending.empty())
    {
        const bool isConnected = SendResponse(channel, connection);
        return isConnected;
    }

    std::array<char, WEB_BUFFER_BYTES> buffer;
    const ssize_t size = connection.socket.Receive(buffer);
    if (size < 0)
    {
        return errno == EAGAIN || errno == EINTR;
    }

    if (size == 0)
    {
        return false;
    }

    // 브라우저는 요청마다 포트가 바뀌므로 IP로만 구분한다.
    const std::string address = connection.socket.GetPeerAddress();
    AddClient(KClientType::WEB, address.substr(0, address.find(':')));

    connection.received.append(buffer.data(), static_cast<std::size_t>(size));
    if (connection.received.size() > MAX_REQUEST_BYTES)
    {
        return false;
    }

    if (!KHttp::IsComplete(connection.received))
    {
        return true;
    }

    KDroneStatus status;
    {
        std::scoped_lock lock(mutex);
        status = droneStatus;
    }
    connection.sending = KDashboard::MakeResponse(connection.received, status);
    const bool isConnected = SendResponse(channel, connection);
    return isConnected;
}

bool KNetworkManager::SendResponse(const KChannel &channel, KConnection &connection)
{
    while (connection.sentSize < connection.sending.size())
    {
        const std::string_view remaining = std::string_view(connection.sending).substr(connection.sentSize);
        const ssize_t sent = connection.socket.Send(remaining);
        if (sent < 0)
        {
            if (errno != EAGAIN && errno != EINTR)
            {
                return false;
            }
            // 전송 버퍼가 찼으므로 다시 보낼 수 있을 때 이어서 보낸다.
            const bool isModified = channel.epoll.Modify(connection.socket.GetSocketFd(), EPOLLOUT);
            return isModified;
        }
        connection.sentSize += static_cast<std::size_t>(sent);
    }
    // 요청 하나에 답하면 연결을 끊는다.
    return false;
}

void KNetworkManager::AddDroneData(const std::size_t size, const std::string &sender)
{
    {
        std::scoped_lock lock(mutex);
        ++droneStatus.packetCount;
        droneStatus.byteCount += size;
        droneStatus.lastSender = sender;
        droneStatus.lastReceived = std::chrono::steady_clock::now();
    }
    AddClient(KClientType::DRONE, sender);

    // TODO: 패킷 헤더를 해석해 종류별로 처리. 지금은 크기와 보낸 쪽만 남기고, TCP는 한 번에 읽은 만큼을 하나로 센다.
    KLOG_DEBUG("%zu바이트를 받았습니다. (%s)", size, sender.c_str());
}

void KNetworkManager::AddClient(const KClientType type, const std::string &address)
{
    const std::chrono::steady_clock::time_point now = std::chrono::steady_clock::now();
    std::scoped_lock lock(mutex);
    const auto found = clients.find(address);
    if (found != clients.end())
    {
        found->second.lastReceived = now;
        return;
    }

    RemoveOldClients();
    if (clients.size() < MAX_CLIENT_INFOS)
    {
        clients[address] = {type, address, now};
    }
}

void KNetworkManager::RemoveOldClients()
{
    const std::chrono::steady_clock::time_point now = std::chrono::steady_clock::now();
    std::erase_if(clients, [now](const auto &item) { return now - item.second.lastReceived >= CLIENT_KEEP_TIME; });
}
} // namespace KDrone
