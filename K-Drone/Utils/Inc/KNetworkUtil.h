#pragma once

namespace KDrone
{
// 네트워크 코드에서 같이 쓰는 함수 모음.
class KNetworkUtil final
{
public:
    KNetworkUtil() = delete;

    [[nodiscard]] static bool ParseAddress(const std::string &ip, const std::uint16_t port, sockaddr_in &parsed);
    [[nodiscard]] static bool IsIpAddress(const std::string &ip);
    [[nodiscard]] static bool IsHttpAddress(const std::string &address);
    [[nodiscard]] static bool ParsePort(const std::string_view text, std::uint16_t &port);
    // "127.0.0.1:9000" 형식
    [[nodiscard]] static std::string AddressToString(const sockaddr_in &address);
    // setsockopt()으로 정수 옵션 하나를 정한다. 실패하면 원인은 errno에 남는다.
    [[nodiscard]] static bool SetSocketOption(const int socketFd, const int level, const int name, const int value);
};
} // namespace KDrone
