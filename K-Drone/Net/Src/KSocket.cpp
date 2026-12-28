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

#pragma region 클라이언트 전용 (ClientTest)
KSocket KSocket::Connect(const std::string &address, const std::uint16_t port)
{
    sockaddr_in server{};
    if (!KNetworkUtil::ParseAddress(address, port, server))
    {
        return {};
    }

    KSocket client(socket(AF_INET, SOCK_STREAM | SOCK_CLOEXEC, 0));
    if (!client.IsValid() ||
        connect(client.socketFd, reinterpret_cast<const sockaddr *>(&server), sizeof(server)) != 0)
    {
        return {};
    }
    return client;
}
#pragma endregion

bool KSocket::Send(const std::string_view data) const
{
    // MSG_NOSIGNAL: 끊긴 상대에게 보내도 SIGPIPE로 프로그램이 죽지 않게 한다.
    const ssize_t sent = send(socketFd, data.data(), data.size(), MSG_NOSIGNAL | MSG_DONTWAIT);
    return sent >= 0 && static_cast<std::size_t>(sent) == data.size();
}

ssize_t KSocket::Receive(const std::span<char> buffer) const
{
    const ssize_t received = recv(socketFd, buffer.data(), buffer.size(), 0);
    return received;
}

ssize_t KSocket::ReceiveFrom(const std::span<char> buffer, sockaddr_in &sender) const
{
    sockaddr *const senderAddress = reinterpret_cast<sockaddr *>(&sender);
    socklen_t senderSize = sizeof(sender);
    const ssize_t received = recvfrom(socketFd, buffer.data(), buffer.size(), 0, senderAddress, &senderSize);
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
    return KNetworkUtil::AddressToString(peer);
}
} // namespace KDrone
