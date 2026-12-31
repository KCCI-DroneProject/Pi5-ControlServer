#include "KSocket.h"

#include "KNetworkUtil.h"

namespace KDrone
{
KSocket::~KSocket()
{
    if (IsValid())
    {
        close(socketFd);
    }
}

KSocket &KSocket::operator=(KSocket &&other) noexcept
{
    // 원래 갖고 있던 소켓은 other가 소멸할 때 닫힌다.
    std::swap(socketFd, other.socketFd);
    return *this;
}

KSocket KSocket::Open(const KServerConfig &inConfig)
{
    sockaddr_in address{};
    if (!KNetworkUtil::ParseAddress(inConfig.address, inConfig.port, address))
    {
        errno = EINVAL;
        return {};
    }

    const bool isTCP = inConfig.protocol == KProtocol::TCP;
    const int type = isTCP ? SOCK_STREAM : SOCK_DGRAM;
    KSocket opened(socket(AF_INET, type | SOCK_NONBLOCK | SOCK_CLOEXEC, 0));
    if (!opened.IsValid())
    {
        return {};
    }

    // SO_REUSEADDR: 서버를 다시 켤 때 이전 연결이 정리되길 기다리지 않고 바로 포트를 연다.
    // UDP에 쓰면 다른 프로그램과 같은 포트가 겹쳐 열릴 수 있어 TCP에만 쓴다.
    if (isTCP && !KNetworkUtil::SetSocketOption(opened.socketFd, SOL_SOCKET, SO_REUSEADDR, 1))
    {
        return {};
    }

    if (bind(opened.socketFd, reinterpret_cast<const sockaddr *>(&address), sizeof(address)) != 0)
    {
        return {};
    }

    if (isTCP && listen(opened.socketFd, SOMAXCONN) != 0)
    {
        return {};
    }
    return opened;
}

KSocket KSocket::Accept() const
{
    KSocket accepted(accept4(socketFd, nullptr, nullptr, SOCK_NONBLOCK | SOCK_CLOEXEC));
    return accepted;
}

#pragma region 클라이언트 전용 (ClientTest)
KSocket KSocket::Connect(const std::string &inAddress, const std::uint16_t port, const int type)
{
    sockaddr_in server{};
    if (!KNetworkUtil::ParseAddress(inAddress, port, server))
    {
        return {};
    }

    KSocket client(socket(AF_INET, type | SOCK_CLOEXEC, 0));
    if (!client.IsValid() ||
        connect(client.socketFd, reinterpret_cast<const sockaddr *>(&server), sizeof(server)) != 0)
    {
        return {};
    }
    return client;
}
#pragma endregion

ssize_t KSocket::Send(const std::string_view inData) const
{
    // MSG_NOSIGNAL: 끊긴 상대에게 보내도 SIGPIPE로 프로그램이 죽지 않게 한다.
    const ssize_t sent = send(socketFd, inData.data(), inData.size(), MSG_NOSIGNAL | MSG_DONTWAIT);
    return sent;
}

ssize_t KSocket::Receive(const std::span<char> outBuffer) const
{
    const ssize_t received = recv(socketFd, outBuffer.data(), outBuffer.size(), 0);
    return received;
}

ssize_t KSocket::ReceiveFrom(const std::span<char> outBuffer, sockaddr_in &outSender) const
{
    sockaddr *const senderAddress = reinterpret_cast<sockaddr *>(&outSender);
    socklen_t senderSize = sizeof(outSender);
    const ssize_t received = recvfrom(socketFd, outBuffer.data(), outBuffer.size(), 0, senderAddress, &senderSize);
    return received;
}

std::string KSocket::GetPeerAddress() const
{
    sockaddr_in peer{};
    socklen_t size = sizeof(peer);
    if (getpeername(socketFd, reinterpret_cast<sockaddr *>(&peer), &size) != 0)
    {
        return "?";
    }
    const std::string address = KNetworkUtil::AddressToString(peer);
    return address;
}
} // namespace KDrone
