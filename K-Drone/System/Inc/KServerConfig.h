#pragma once

namespace KDrone
{
enum class KProtocol
{
    UDP,
    TCP,
};

[[nodiscard]] constexpr const char *GetProtocolName(const KProtocol protocol)
{
    return protocol == KProtocol::TCP ? "TCP" : "UDP";
}

struct KServerConfig final
{
    KProtocol protocol = KProtocol::UDP;
    std::string address;
    std::uint16_t port = 0;
};
} // namespace KDrone
