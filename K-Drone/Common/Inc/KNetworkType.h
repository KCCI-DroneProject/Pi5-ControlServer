#pragma once

#include "KConfigType.h"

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

// 드론 쪽에서 지금까지 받은 양과 마지막으로 보낸 상대.
struct KDroneStatus final
{
    KProtocol protocol = KProtocol::UDP;
    std::string openAddress; // 닫혀 있으면 빈 문자열
    std::uint64_t packetCount = 0;
    std::uint64_t byteCount = 0;
    std::string lastSender;
    std::chrono::steady_clock::time_point lastReceived;
};
} // namespace KDrone
