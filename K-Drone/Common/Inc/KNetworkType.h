#pragma once

namespace KDrone
{
enum class KClientType
{
    DRONE,
    WEB,
};

// 서버에 데이터를 보낸 상대 하나.
struct KClientInfo final
{
    KClientType type = KClientType::DRONE;
    std::string address;
    std::chrono::steady_clock::time_point lastReceived;
};
} // namespace KDrone
