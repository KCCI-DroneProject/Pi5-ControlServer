#pragma once

namespace KDrone
{
// 네트워크 코드에서 같이 쓰는 함수 모음.
class KNetworkUtil final
{
public:
    KNetworkUtil() = delete;

    // 글자를 소켓 함수용 주소로 바꾼다. "127.0.0.1" 같은 IPv4 주소만 받는다. 형식이 틀리면 false이고 errno는 EINVAL이다.
    [[nodiscard]] static bool ParseAddress(const std::string &ip, const std::uint16_t port, sockaddr_in &parsed);
    // "127.0.0.1" 같은 IPv4 주소면 true다.
    [[nodiscard]] static bool IsIpAddress(const std::string &ip);
    // 1~65535만 받는다. 형식이 틀리면 false다.
    [[nodiscard]] static bool ParsePort(const std::string_view text, std::uint16_t &port);
    // "127.0.0.1:9000" 형식
    [[nodiscard]] static std::string AddressToString(const sockaddr_in &address);
    // setsockopt()으로 정수 옵션 하나를 정한다. 실패하면 원인은 errno에 남는다.
    [[nodiscard]] static bool SetSocketOption(const int socketFd, const int level, const int name, const int value);
};
} // namespace KDrone
