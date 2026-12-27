#include "KSocket.h"

namespace KDrone
{
namespace
{
// 랜선이 빠지거나 Wi-Fi가 끊긴 상대를 25초쯤 뒤에 끊는다. (10초 뒤부터 5초 간격으로 3번 확인)
constexpr int KEEPALIVE_IDLE_SECONDS = 10;
constexpr int KEEPALIVE_INTERVAL_SECONDS = 5;
constexpr int KEEPALIVE_COUNT = 3;

bool SetOption(const int descriptor, const int level, const int name, const int value)
{
    return setsockopt(descriptor, level, name, &value, sizeof(value)) == 0;
}
} // namespace

KSocket::KSocket(const int descriptor) : descriptor(descriptor)
{
}

KSocket::~KSocket()
{
    if (IsValid())
    {
        close(descriptor);
    }
}

KSocket::KSocket(KSocket &&other) noexcept : descriptor(std::exchange(other.descriptor, -1))
{
}

KSocket &KSocket::operator=(KSocket &&other) noexcept
{
    // 원래 갖고 있던 소켓은 other가 소멸할 때 닫힌다.
    std::swap(descriptor, other.descriptor);
    return *this;
}

KSocket KSocket::Listen(const std::uint16_t port)
{
    KSocket server(socket(AF_INET, SOCK_STREAM | SOCK_NONBLOCK | SOCK_CLOEXEC, 0));
    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_port = htons(port);
    address.sin_addr.s_addr = htonl(INADDR_ANY);

    // SO_REUSEADDR: 서버를 다시 켤 때 이전 연결이 정리되길 기다리지 않고 바로 포트를 연다.
    if (!server.IsValid() || !SetOption(server.descriptor, SOL_SOCKET, SO_REUSEADDR, 1) ||
        bind(server.descriptor, reinterpret_cast<const sockaddr *>(&address), sizeof(address)) != 0 ||
        listen(server.descriptor, SOMAXCONN) != 0)
    {
        return {};
    }
    return server;
}

KSocket KSocket::Connect(const std::string &address, const std::uint16_t port)
{
    sockaddr_in server{};
    server.sin_family = AF_INET;
    server.sin_port = htons(port);
    if (inet_pton(AF_INET, address.c_str(), &server.sin_addr) != 1)
    {
        errno = EINVAL;
        return {};
    }

    KSocket client(socket(AF_INET, SOCK_STREAM | SOCK_CLOEXEC, 0));
    if (!client.IsValid() ||
        connect(client.descriptor, reinterpret_cast<const sockaddr *>(&server), sizeof(server)) != 0)
    {
        return {};
    }
    return client;
}

KSocket KSocket::Accept() const
{
    KSocket client(accept4(descriptor, nullptr, nullptr, SOCK_NONBLOCK | SOCK_CLOEXEC));
    if (!client.IsValid() || !SetOption(client.descriptor, SOL_SOCKET, SO_KEEPALIVE, 1) ||
        !SetOption(client.descriptor, IPPROTO_TCP, TCP_KEEPIDLE, KEEPALIVE_IDLE_SECONDS) ||
        !SetOption(client.descriptor, IPPROTO_TCP, TCP_KEEPINTVL, KEEPALIVE_INTERVAL_SECONDS) ||
        !SetOption(client.descriptor, IPPROTO_TCP, TCP_KEEPCNT, KEEPALIVE_COUNT))
    {
        return {};
    }
    return client;
}

bool KSocket::Send(const std::string_view data) const
{
    // MSG_NOSIGNAL: 끊긴 상대에게 보내도 SIGPIPE로 프로그램이 죽지 않게 한다.
    const ssize_t sent = send(descriptor, data.data(), data.size(), MSG_NOSIGNAL | MSG_DONTWAIT);
    return sent >= 0 && static_cast<std::size_t>(sent) == data.size();
}

ssize_t KSocket::Receive(const std::span<char> buffer) const
{
    return recv(descriptor, buffer.data(), buffer.size(), 0);
}

void KSocket::Shutdown() const
{
    shutdown(descriptor, SHUT_RDWR);
}

bool KSocket::IsValid() const
{
    return descriptor >= 0;
}

int KSocket::GetDescriptor() const
{
    return descriptor;
}

std::string KSocket::GetPeerAddress() const
{
    sockaddr_in peer{};
    socklen_t size = sizeof(peer);
    std::array<char, INET_ADDRSTRLEN> text{};
    if (getpeername(descriptor, reinterpret_cast<sockaddr *>(&peer), &size) != 0 ||
        inet_ntop(AF_INET, &peer.sin_addr, text.data(), text.size()) == nullptr)
    {
        return "?";
    }
    return std::format("{}:{}", text.data(), ntohs(peer.sin_port));
}
} // namespace KDrone
