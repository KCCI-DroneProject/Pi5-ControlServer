#pragma once

#include "KConfigType.h"
#include "KEpoll.h"
#include "KSocket.h"

namespace KDrone
{
enum class KSessionType
{
    DRONE,
    WEB,
};

// 서버에 데이터를 보낸 상대 하나. 소켓은 KNetworkManager가 갖는다.
struct KSession final
{
    KSessionType type = KSessionType::DRONE;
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

// TCP 접속 하나.
struct KConnection final
{
    KSocket socket;
    std::string received; // 아직 처리하지 않은 데이터
    std::string sending;
    std::size_t sentSize = 0;
    std::chrono::steady_clock::time_point connectedAt;
};

// 열려 있는 서버 하나에 필요한 것들. 도는 동안 config를 뺀 나머지는 자기 스레드만 건드린다.
struct KServerContext final
{
    explicit KServerContext(const KSessionType _type) : type(_type) {}

    const KSessionType type;
    KServerConfig config;
    KEpoll epoll;
    KSocket socket;
    std::unordered_map<int, KConnection> connections; // 키는 소켓 번호
    std::jthread thread;                              // 위의 것들보다 먼저 끝나도록 마지막에 둔다.
};
} // namespace KDrone
