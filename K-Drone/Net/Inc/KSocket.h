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
    // address는 "127.0.0.1" 같은 IPv4 주소다.
    [[nodiscard]] static KSocket Connect(const std::string &address, const std::uint16_t port);
    [[nodiscard]] KSocket Accept() const;

    // 기다리지 않고 보낸다. 전부 보내지 못하면 false다.
    [[nodiscard]] bool Send(const std::string_view data) const;
    // 받은 바이트 수. 상대가 연결을 끊었으면 0, 오류면 음수다.
    [[nodiscard]] ssize_t Receive(const std::span<char> buffer) const;
    // 닫지 않고 연결만 끊는다. 다른 스레드의 poll()이 깨어난다.
    void Shutdown() const;

    [[nodiscard]] bool IsValid() const;
    [[nodiscard]] int GetDescriptor() const;
    [[nodiscard]] std::string GetPeerAddress() const;

private:
    explicit KSocket(const int descriptor);

    int descriptor = -1;
};
} // namespace KDrone
