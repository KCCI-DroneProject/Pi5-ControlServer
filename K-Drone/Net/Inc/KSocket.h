#pragma once

namespace KDrone
{
// TCP 소켓 하나를 소유하고 소멸할 때 닫는다. 실패하면 IsValid()가 false이고 원인은 errno에 남는다.
class KSocket final
{
public:
    KSocket() = default;
    ~KSocket();
    KSocket(KSocket &&other) noexcept;
    KSocket &operator=(KSocket &&other) noexcept;
    KSocket(const KSocket &) = delete;
    KSocket &operator=(const KSocket &) = delete;

    [[nodiscard]] static KSocket Listen(const std::uint16_t port);
    [[nodiscard]] static KSocket Connect(const std::string &address, const std::uint16_t port);
    [[nodiscard]] KSocket Accept() const;

    [[nodiscard]] bool Send(const std::string_view data) const;
    [[nodiscard]] ssize_t Receive(const std::span<char> buffer) const;

    void Shutdown() const;

    [[nodiscard]] bool IsValid() const;
    [[nodiscard]] int GetSocketFd() const;
    [[nodiscard]] std::string GetPeerAddress() const;

private:
    explicit KSocket(const int socketFd);

    int socketFd = -1;
};
} // namespace KDrone
