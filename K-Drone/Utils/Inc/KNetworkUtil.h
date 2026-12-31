#pragma once

namespace KDrone
{
// 네트워크 코드에서 같이 쓰는 함수 모음.
class KNetworkUtil final
{
public:
    KNetworkUtil() = delete;

    [[nodiscard]] static bool ParseAddress(const std::string &inIp, const std::uint16_t port, sockaddr_in &outParsed);
    [[nodiscard]] static bool IsIpAddress(const std::string &inIp);
    [[nodiscard]] static bool IsHttpAddress(const std::string &inAddress);
    [[nodiscard]] static bool ParsePort(const std::string_view inText, std::uint16_t &outPort);
    // "127.0.0.1:9000" 형식
    [[nodiscard]] static std::string AddressToString(const sockaddr_in &inAddress);
    // 복사하지 않고 같은 메모리를 가리킨다. inData가 살아 있는 동안만 쓴다.
    [[nodiscard]] static std::span<const std::uint8_t> ToBytes(const std::string_view inData);
    // setsockopt()으로 정수 옵션 하나를 정한다. 실패하면 원인은 errno에 남는다.
    [[nodiscard]] static bool SetSocketOption(const int socketFd, const int level, const int name, const int value);
};
} // namespace KDrone
