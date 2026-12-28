#pragma once

#include "KDefine.h"

namespace KDrone
{
enum class KProtocol
{
    UDP,
    TCP,
};

struct KServerConfig final
{
    KProtocol protocol = KProtocol::UDP;
    std::string address = SERVER_ADDRESS;
    std::uint16_t port = SERVER_PORT;
};
} // namespace KDrone
