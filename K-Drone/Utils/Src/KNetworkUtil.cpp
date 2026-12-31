#include "KNetworkUtil.h"

namespace KDrone
{
bool KNetworkUtil::ParseAddress(const std::string &inIp, const std::uint16_t port, sockaddr_in &outParsed)
{
    outParsed = {};
    outParsed.sin_family = AF_INET;
    outParsed.sin_port = htons(port);
    if (inet_pton(AF_INET, inIp.c_str(), &outParsed.sin_addr) != 1)
    {
        errno = EINVAL;
        return false;
    }
    return true;
}

bool KNetworkUtil::IsIpAddress(const std::string &inIp)
{
    sockaddr_in parsed{};
    const bool isValid = ParseAddress(inIp, 0, parsed);
    return isValid;
}

bool KNetworkUtil::IsHttpAddress(const std::string &inAddress)
{
    constexpr std::string_view PREFIX = "http://";
    constexpr std::string_view HOST_CHARACTERS = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789.-:";
    if (!inAddress.starts_with(PREFIX))
    {
        return false;
    }

    const std::string_view host = std::string_view(inAddress).substr(PREFIX.size());
    return !host.empty() && host.find_first_not_of(HOST_CHARACTERS) == std::string_view::npos;
}

bool KNetworkUtil::ParsePort(const std::string_view inText, std::uint16_t &outPort)
{
    const char *const end = inText.data() + inText.size();
    const std::from_chars_result result = std::from_chars(inText.data(), end, outPort);
    return result.ec == std::errc() && result.ptr == end && outPort != 0;
}

std::string KNetworkUtil::AddressToString(const sockaddr_in &inAddress)
{
    std::array<char, INET_ADDRSTRLEN> text{};
    if (inet_ntop(AF_INET, &inAddress.sin_addr, text.data(), text.size()) == nullptr)
    {
        return "?";
    }
    const std::string result = std::format("{}:{}", text.data(), ntohs(inAddress.sin_port));
    return result;
}

std::span<const std::uint8_t> KNetworkUtil::ToBytes(const std::string_view inData)
{
    const std::span<const std::uint8_t> bytes(reinterpret_cast<const std::uint8_t *>(inData.data()), inData.size());
    return bytes;
}

bool KNetworkUtil::SetSocketOption(const int socketFd, const int level, const int name, const int value)
{
    const int result = setsockopt(socketFd, level, name, &value, sizeof(value));
    return result == 0;
}
} // namespace KDrone
