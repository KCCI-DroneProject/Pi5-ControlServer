#include "KNetworkManager.h"

#include "KConfig.h"
#include "KDashboard.h"
#include "KHttp.h"
#include "KLogger.h"
#include "KNetworkUtil.h"
#include "KPacketHandler.h"
#include "KSessionManager.h"

namespace KDrone
{
// 종료 요청과 오래된 웹 연결을 확인하는 주기.
constexpr std::chrono::milliseconds EPOLL_TIMEOUT{200};
constexpr std::size_t MAX_EPOLL_EVENTS = 16;
constexpr std::chrono::milliseconds ACCEPT_RETRY_DELAY{200};

// UDP 패킷 하나에 담을 수 있는 최대 크기.
constexpr std::size_t MAX_DATAGRAM_BYTES = 65507;
constexpr std::size_t DRONE_BUFFER_BYTES = 65536;
constexpr std::size_t WEB_BUFFER_BYTES = 1024;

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
    CloseServer(web);
    CloseServer(drone);
}

bool KNetworkManager::Open()
{
    if (!OpenServer(drone))
    {
        return false;
    }

    if (!OpenServer(web))
    {
        KLOG_WARN("대시보드 없이 계속합니다.");
    }
    return true;
}

bool KNetworkManager::SetDroneConfig(const KServerConfig &newConfig)
{
    const KServerConfig oldConfig = drone.config;
    CloseServer(drone);
    drone.config = newConfig;
    if (OpenServer(drone))
    {
        return true;
    }

    drone.config = oldConfig;
    if (!OpenServer(drone))
    {
        KLOG_ERROR("[%s] 이전 설정으로도 열지 못해 꺼져 있습니다.", drone.config.name.c_str());
    }
    return false;
}

bool KNetworkManager::OpenServer(KServerContext &server)
{
    const KServerConfig &config = server.config;
    const std::string address = std::format("{}:{}", config.address, config.port);
    KSocket opened = KSocket::Open(config);
    const bool isAdded = opened.IsValid() && server.epoll.Add(opened.GetSocketFd());
    if (!isAdded)
    {
        KLOG_ERROR("[%s] 열지 못했습니다: %s (%s %s)", config.name.c_str(), std::strerror(errno),
                   GetProtocolName(config.protocol), address.c_str());
        return false;
    }

    if (server.type == KSessionType::DRONE)
    {
        std::scoped_lock lock(mutex);
        droneStatus.protocol = config.protocol;
        droneStatus.openAddress = address;
    }

    server.socket = std::move(opened);
    if (server.type == KSessionType::DRONE)
    {
        server.thread = std::jthread([this](const std::stop_token stopToken) { RunDrone(stopToken); });
    }
    else
    {
        server.thread = std::jthread([this](const std::stop_token stopToken) { RunWeb(stopToken); });
    }
    KLOG_INFO("[%s] 열었습니다. (%s %s)", config.name.c_str(), GetProtocolName(config.protocol), address.c_str());
    return true;
}

void KNetworkManager::CloseServer(KServerContext &server)
{
    // 스레드가 소켓을 쓰므로 끝날 때까지 기다린 뒤 닫는다.
    server.thread = std::jthread();
    server.connections.clear();
    server.socket = KSocket();

    if (server.type == KSessionType::DRONE)
    {
        std::scoped_lock lock(mutex);
        droneStatus.openAddress.clear();
    }
}

void KNetworkManager::RunDrone(const std::stop_token stopToken)
{
    std::array<epoll_event, MAX_EPOLL_EVENTS> events;
    while (!stopToken.stop_requested())
    {
        const int count = drone.epoll.Wait(events, EPOLL_TIMEOUT);
        if (count < 0 && errno != EINTR)
        {
            KLOG_ERROR("[%s] 멈춥니다: %s", drone.config.name.c_str(), std::strerror(errno));
            return;
        }

        for (int index = 0; index < count; ++index)
        {
            const int socketFd = events[index].data.fd;
            if (socketFd != drone.socket.GetSocketFd())
            {
                const bool isConnected = OnDroneReady(drone.connections.at(socketFd));
                if (!isConnected)
                {
                    drone.connections.erase(socketFd);
                }
            }
            else if (drone.config.protocol == KProtocol::UDP)
            {
                OnReceiveUDP(drone);
            }
            else
            {
                OnConnect(drone);
            }
        }
    }
}

void KNetworkManager::RunWeb(const std::stop_token stopToken)
{
    std::array<epoll_event, MAX_EPOLL_EVENTS> events;
    while (!stopToken.stop_requested())
    {
        const int count = web.epoll.Wait(events, EPOLL_TIMEOUT);
        if (count < 0 && errno != EINTR)
        {
            KLOG_ERROR("[%s] 멈춥니다: %s", web.config.name.c_str(), std::strerror(errno));
            return;
        }

        for (int index = 0; index < count; ++index)
        {
            const int socketFd = events[index].data.fd;
            if (socketFd == web.socket.GetSocketFd())
            {
                OnConnect(web);
                continue;
            }

            const bool isConnected = OnWebReady(web, web.connections.at(socketFd));
            if (!isConnected)
            {
                web.connections.erase(socketFd);
            }
        }

        // 시간 안에 요청을 끝내지 않은 연결을 끊는다.
        const std::chrono::steady_clock::time_point now = std::chrono::steady_clock::now();
        const std::chrono::seconds timeout = KConfig::GetInstance().GetWebConfig().clientTimeout;
        std::erase_if(web.connections,
                      [now, timeout](const auto &item) { return now - item.second.connectedAt >= timeout; });
    }
}

void KNetworkManager::OnConnect(KServerContext &server)
{
    const char *const name = server.config.name.c_str();
    KSocket accepted = server.socket.Accept();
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
    const bool isDrone = server.type == KSessionType::DRONE;
    const std::string address = accepted.GetPeerAddress();
    const std::size_t maxClients = isDrone ? KConfig::GetInstance().GetDroneConfig().maxClients
                                           : KConfig::GetInstance().GetWebConfig().maxClients;
    if (server.connections.size() >= maxClients)
    {
        if (isDrone)
        {
            KLOG_WARN("[%s] 접속이 너무 많아 거절했습니다: %s", name, address.c_str());
        }
        return;
    }

    const int socketFd = accepted.GetSocketFd();
    const bool isReady = !isDrone || SetKeepalive(socketFd);
    const bool isAdded = isReady && server.epoll.Add(socketFd);
    if (!isAdded)
    {
        KLOG_WARN("[%s] 접속을 설정하지 못해 끊습니다: %s (%s)", name, address.c_str(), std::strerror(errno));
        return;
    }

    KConnection &connection = server.connections[socketFd];
    connection.socket = std::move(accepted);
    connection.connectedAt = std::chrono::steady_clock::now();
    if (isDrone)
    {
        KLOG_INFO("[%s] 접속했습니다: %s", name, address.c_str());
    }
}

void KNetworkManager::OnReceiveUDP(const KServerContext &server)
{
    std::array<char, MAX_DATAGRAM_BYTES> buffer;
    sockaddr_in sender{};
    const ssize_t size = server.socket.ReceiveFrom(buffer, sender);
    if (size < 0)
    {
        if (errno != EAGAIN && errno != EINTR)
        {
            KLOG_WARN("UDP 패킷을 받지 못했습니다: %s", std::strerror(errno));
        }
        return;
    }

    const std::string address = KNetworkUtil::AddressToString(sender);
    const std::string_view packet(buffer.data(), static_cast<std::size_t>(size));
    AddDroneData(packet.size(), address);
    KPacketHandler::ProcessPacket(packet, address);
}

bool KNetworkManager::OnDroneReady(KConnection &connection)
{
    std::array<char, DRONE_BUFFER_BYTES> buffer;
    const ssize_t size = connection.socket.Receive(buffer);
    if (size > 0)
    {
        connection.received.append(buffer.data(), static_cast<std::size_t>(size));
        const bool isValid = ProcessStream(connection);
        return isValid;
    }

    if (size < 0 && (errno == EAGAIN || errno == EINTR))
    {
        return true;
    }

    KLOG_INFO("TCP 연결이 끝났습니다. (%s)", size == 0 ? "상대가 끊음" : std::strerror(errno));
    return false;
}

bool KNetworkManager::ProcessStream(KConnection &connection)
{
    // TCP는 패킷이 나뉘거나 붙어서 올 수 있으므로 다 온 것만 하나씩 꺼낸다.
    const std::string address = connection.socket.GetPeerAddress();
    std::string_view remaining = connection.received;
    while (true)
    {
        std::size_t packetSize = 0;
        if (!KPacketHandler::FindPacket(remaining, packetSize))
        {
            KLOG_WARN("패킷이 아닌 데이터가 와서 연결을 끊습니다. (%s)", address.c_str());
            return false;
        }

        if (packetSize == 0)
        {
            break;
        }
        AddDroneData(packetSize, address);
        KPacketHandler::ProcessPacket(remaining.substr(0, packetSize), address);
        remaining.remove_prefix(packetSize);
    }
    connection.received.erase(0, connection.received.size() - remaining.size());
    return true;
}

bool KNetworkManager::OnWebReady(const KServerContext &server, KConnection &connection)
{
    if (!connection.sending.empty())
    {
        const bool isConnected = SendResponse(server, connection);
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
    KSessionManager::GetInstance().Update(KSessionType::WEB, address.substr(0, address.find(':')));

    connection.received.append(buffer.data(), static_cast<std::size_t>(size));
    if (connection.received.size() > KConfig::GetInstance().GetWebConfig().maxRequestBytes)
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
    const std::string &fileServer = KConfig::GetInstance().GetWebConfig().fileServer;
    connection.sending = KDashboard::MakeResponse(connection.received, status, fileServer);
    const bool isConnected = SendResponse(server, connection);
    return isConnected;
}

bool KNetworkManager::SendResponse(const KServerContext &server, KConnection &connection)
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
            const bool isModified = server.epoll.Modify(connection.socket.GetSocketFd(), EPOLLOUT);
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
    KSessionManager::GetInstance().Update(KSessionType::DRONE, sender);

    KLOG_DEBUG("%zu바이트를 받았습니다. (%s)", size, sender.c_str());
}
} // namespace KDrone
