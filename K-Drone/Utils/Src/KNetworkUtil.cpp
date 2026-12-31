#include "KNetworkUtil.h"

namespace KDrone
{
bool KNetworkUtil::ParseAddress(const std::string &ip, const std::uint16_t port, sockaddr_in &parsed)
{
    parsed = {};
    parsed.sin_family = AF_INET;
    parsed.sin_port = htons(port);
    if (inet_pton(AF_INET, ip.c_str(), &parsed.sin_addr) != 1)
    {
        errno = EINVAL;
        return false;
    }
    return true;
}

bool KNetworkUtil::IsIpAddress(const std::string &ip)
{
    sockaddr_in parsed{};
    const bool isValid = ParseAddress(ip, 0, parsed);
    return isValid;
}

bool KNetworkUtil::IsHttpAddress(const std::string &address)
{
    constexpr std::string_view PREFIX = "http://";
    constexpr std::string_view HOST_CHARACTERS = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789.-:";
    if (!address.starts_with(PREFIX))
    {
        return false;
    }

    const std::string_view host = std::string_view(address).substr(PREFIX.size());
    return !host.empty() && host.find_first_not_of(HOST_CHARACTERS) == std::string_view::npos;
}

bool KNetworkUtil::ParsePort(const std::string_view text, std::uint16_t &port)
{
    const char *const end = text.data() + text.size();
    const std::from_chars_result result = std::from_chars(text.data(), end, port);
    return result.ec == std::errc() && result.ptr == end && port != 0;
}

std::string KNetworkUtil::AddressToString(const sockaddr_in &address)
{
    std::array<char, INET_ADDRSTRLEN> text{};
    if (inet_ntop(AF_INET, &address.sin_addr, text.data(), text.size()) == nullptr)
    {
        return "?";
    }
    const std::string result = std::format("{}:{}", text.data(), ntohs(address.sin_port));
    return result;
}

bool KNetworkUtil::SetSocketOption(const int socketFd, const int level, const int name, const int value)
{
    const int result = setsockopt(socketFd, level, name, &value, sizeof(value));
    return result == 0;
}
} // namespace KDrone
