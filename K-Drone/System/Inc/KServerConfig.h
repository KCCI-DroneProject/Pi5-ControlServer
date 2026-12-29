#pragma once

#include "KDefine.h"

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
    std::string name; // 로그와 콘솔에 보이는 이름
    KProtocol protocol = KProtocol::UDP;
    std::string address;
    std::uint16_t port = 0;
};

// 드론 서버 설정. config.yaml의 drone 항목이다.
struct KDroneConfig final
{
    KServerConfig server{"드론 서버", KProtocol::UDP, K_SERVER_ADDRESS, K_SERVER_PORT};

    // 아래는 TCP일 때만 쓴다.
    std::size_t maxClients = 32;
    // 응답 없는 상대를 끊는 시간: keepaliveIdle + keepaliveInterval * keepaliveCount
    std::chrono::seconds keepaliveIdle{10};
    std::chrono::seconds keepaliveInterval{5};
    int keepaliveCount = 3;
};

// 대시보드 설정. config.yaml의 web 항목이다.
struct KWebConfig final
{
    KServerConfig server{"대시보드", KProtocol::TCP, K_SERVER_ADDRESS, K_WEB_PORT};

    std::size_t maxClients = 32;
    // 요청 하나를 받아 답할 때까지 기다리는 시간. 지나면 끊는다.
    std::chrono::seconds clientTimeout{5};
};
} // namespace KDrone
