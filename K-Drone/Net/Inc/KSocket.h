#pragma once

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

#pragma region 클라이언트 전용 (ClientTest)
    // type은 SOCK_DGRAM(UDP)이나 SOCK_STREAM(TCP)이다.
    [[nodiscard]] static KSocket Connect(const std::string &address, const std::uint16_t port, const int type);
#pragma endregion

    [[nodiscard]] ssize_t Send(const std::string_view data) const;
    [[nodiscard]] ssize_t Receive(const std::span<char> buffer) const;
    // UDP용. 패킷 하나를 받고 보낸 쪽 주소를 sender에 채운다.
    [[nodiscard]] ssize_t ReceiveFrom(const std::span<char> buffer, sockaddr_in &sender) const;

    void Shutdown() const { shutdown(socketFd, SHUT_RDWR); }

    [[nodiscard]] bool IsValid() const { return socketFd >= 0; }
    [[nodiscard]] int GetSocketFd() const { return socketFd; }
    [[nodiscard]] std::string GetPeerAddress() const;

private:
    int socketFd = -1;
};
} // namespace KDrone
