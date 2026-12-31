#pragma once

#include "KConfigType.h"

namespace KDrone
{
class KSocket final
{
public:
    KSocket() = default;
    explicit KSocket(const int _socketFd) : socketFd(_socketFd) {}
    ~KSocket();
    KSocket(KSocket &&other) noexcept : socketFd(std::exchange(other.socketFd, -1)) {}
    KSocket &operator=(KSocket &&other) noexcept;
    KSocket(const KSocket &) = delete;
    KSocket &operator=(const KSocket &) = delete;

    // 서버용. 설정한 주소로 UDP나 TCP 소켓을 연다. 실패하면 빈 소켓이고 원인은 errno에 남는다.
    [[nodiscard]] static KSocket Open(const KServerConfig &inConfig);
    // TCP 서버용. 기다리는 접속 하나를 받는다. 받지 못했으면 빈 소켓이고 원인은 errno에 남는다.
    [[nodiscard]] KSocket Accept() const;

#pragma region 클라이언트 전용 (ClientTest)
    // type은 SOCK_DGRAM(UDP)이나 SOCK_STREAM(TCP)이다.
    [[nodiscard]] static KSocket Connect(const std::string &inAddress, const std::uint16_t port, const int type);
#pragma endregion

    [[nodiscard]] ssize_t Send(const std::string_view inData) const;
    [[nodiscard]] ssize_t Receive(const std::span<char> outBuffer) const;
    // UDP용. 패킷 하나를 받고 보낸 쪽 주소를 outSender에 채운다.
    [[nodiscard]] ssize_t ReceiveFrom(const std::span<char> outBuffer, sockaddr_in &outSender) const;

    void Shutdown() const { shutdown(socketFd, SHUT_RDWR); }

    [[nodiscard]] bool IsValid() const { return socketFd >= 0; }
    [[nodiscard]] int GetSocketFd() const { return socketFd; }
    [[nodiscard]] std::string GetPeerAddress() const;

private:
    int socketFd = -1;
};
} // namespace KDrone
