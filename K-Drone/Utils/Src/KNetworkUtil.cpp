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

std::string KNetworkUtil::AddressToString(const sockaddr_in &address)
{
    std::array<char, INET_ADDRSTRLEN> text{};
    if (inet_ntop(AF_INET, &address.sin_addr, text.data(), text.size()) == nullptr)
    {
        return "?";
    }
    return std::format("{}:{}", text.data(), ntohs(address.sin_port));
}
} // namespace KDrone
