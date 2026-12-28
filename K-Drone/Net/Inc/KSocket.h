#pragma once

namespace KDrone
{
class KSocket final
{
public:
    KSocket() = default;
    explicit KSocket(const int socketFd) : socketFd(socketFd) {}
    ~KSocket();
    KSocket(KSocket &&other) noexcept : socketFd(std::exchange(other.socketFd, -1)) {}
    KSocket &operator=(KSocket &&other) noexcept;
    KSocket(const KSocket &) = delete;
    KSocket &operator=(const KSocket &) = delete;

#pragma region 클라이언트 전용 (ClientTest)
    [[nodiscard]] static KSocket Connect(const std::string &address, const std::uint16_t port);
#pragma endregion

    [[nodiscard]] bool Send(const std::string_view data) const;
    [[nodiscard]] ssize_t Receive(const std::span<char> buffer) const;

    void Shutdown() const { shutdown(socketFd, SHUT_RDWR); }

    [[nodiscard]] bool IsValid() const { return socketFd >= 0; }
    [[nodiscard]] int GetSocketFd() const { return socketFd; }
    [[nodiscard]] std::string GetPeerAddress() const;

private:
    int socketFd = -1;
};
} // namespace KDrone
