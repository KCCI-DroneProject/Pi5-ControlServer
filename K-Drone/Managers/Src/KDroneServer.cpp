#include "KDroneServer.h"

#include "KConfig.h"
#include "KLogger.h"
#include "KNetworkManager.h"
#include "KNetworkUtil.h"

namespace KDrone
{
// UDP 패킷 하나에 담을 수 있는 최대 크기.
constexpr std::size_t MAX_DATAGRAM_BYTES = 65507;
constexpr std::size_t TCP_BUFFER_BYTES = 65536;

void KDroneServer::Init()
{
    config = KConfig::GetInstance().GetDroneConfig().server;
}

KDroneStatus KDroneServer::GetStatus() const
{
    std::scoped_lock lock(statusMutex);
    return status;
}

void KDroneServer::OnOpen()
{
    std::scoped_lock lock(statusMutex);
    status.protocol = config.protocol;
    status.openAddress = std::format("{}:{}", config.address, config.port);
}

void KDroneServer::OnClose()
{
    clients.clear();

    std::scoped_lock lock(statusMutex);
    status.openAddress.clear();
}

void KDroneServer::OnSocketReady(const int socketFd)
{
    if (socketFd != serverSocket.GetSocketFd())
    {
        OnReceiveTCP(socketFd);
        return;
    }

    switch (config.protocol)
    {
    case KProtocol::UDP:
        OnReceiveUDP();
        break;
    case KProtocol::TCP:
        OnConnect();
        break;
    }
}

void KDroneServer::OnReceiveUDP()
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
    AddReceived(static_cast<std::size_t>(size), KNetworkUtil::AddressToString(sender));
}

void KDroneServer::OnConnect()
{
    KSocket accepted = AcceptClient();
    if (!accepted.IsValid())
    {
        return;
    }

    const KDroneConfig &droneConfig = KConfig::GetInstance().GetDroneConfig();
    const std::string address = accepted.GetPeerAddress();
    if (clients.size() >= droneConfig.maxClients)
    {
        KLOG_WARN("접속이 너무 많아 거절했습니다: %s", address.c_str());
        return;
    }

    const int socketFd = accepted.GetSocketFd();
    const int idleSeconds = static_cast<int>(droneConfig.keepaliveIdle.count());
    const int intervalSeconds = static_cast<int>(droneConfig.keepaliveInterval.count());
    if (!KNetworkUtil::SetSocketOption(socketFd, SOL_SOCKET, SO_KEEPALIVE, 1) ||
        !KNetworkUtil::SetSocketOption(socketFd, IPPROTO_TCP, TCP_KEEPIDLE, idleSeconds) ||
        !KNetworkUtil::SetSocketOption(socketFd, IPPROTO_TCP, TCP_KEEPINTVL, intervalSeconds) ||
        !KNetworkUtil::SetSocketOption(socketFd, IPPROTO_TCP, TCP_KEEPCNT, droneConfig.keepaliveCount))
    {
        KLOG_WARN("접속을 설정하지 못해 끊습니다: %s (%s)", address.c_str(), std::strerror(errno));
        return;
    }

    clients[socketFd] = std::move(accepted);
    KLOG_INFO("TCP로 접속했습니다: %s", address.c_str());
}

void KDroneServer::OnReceiveTCP(const int socketFd)
{
    std::array<char, TCP_BUFFER_BYTES> buffer;
    const KSocket &client = clients.at(socketFd);
    const ssize_t size = client.Receive(buffer);
    if (size > 0)
    {
        AddReceived(static_cast<std::size_t>(size), client.GetPeerAddress());
        return;
    }

    if (size < 0 && (errno == EAGAIN || errno == EINTR))
    {
        return;
    }

    KLOG_INFO("TCP 연결이 끝났습니다. (%s)", size == 0 ? "상대가 끊음" : std::strerror(errno));
    clients.erase(socketFd);
}

void KDroneServer::AddReceived(const std::size_t size, const std::string &sender)
{
    {
        std::scoped_lock lock(statusMutex);
        ++status.packetCount;
        status.byteCount += size;
        status.lastSender = sender;
        status.lastReceived = std::chrono::steady_clock::now();
    }
    KNetworkManager::GetInstance().OnReceived(KClientType::DRONE, sender);

    // TODO: 패킷 헤더를 해석해 종류별로 처리. 지금은 크기와 보낸 쪽만 남기고, TCP는 한 번에 읽은 만큼을 하나로 센다.
    KLOG_DEBUG("%s %zu바이트를 받았습니다. (%s)", GetProtocolName(config.protocol), size, sender.c_str());
}
} // namespace KDrone
