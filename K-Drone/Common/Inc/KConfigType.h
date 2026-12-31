#pragma once

#include <spdlog/common.h>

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
    KServerConfig server;

    std::size_t maxClients = 0;
    // 응답 없는 상대를 끊는 시간: keepaliveIdle + keepaliveInterval * keepaliveCount
    std::chrono::seconds keepaliveIdle{0};
    std::chrono::seconds keepaliveInterval{0};
    int keepaliveCount = 0;
};

// 대시보드 설정. config.yaml의 web 항목이다.
struct KWebConfig final
{
    KServerConfig server;

    std::size_t maxClients = 0;
    // 요청 하나를 받아 답할 때까지 기다리는 시간. 지나면 끊는다.
    std::chrono::seconds clientTimeout{0};
    // 요청 하나의 최대 크기. 넘으면 끊는다.
    std::size_t maxRequestBytes = 0;
    std::string fileServer;
};

// 접속자 목록 설정. config.yaml의 session 항목이다.
struct KSessionConfig final
{
    // 이 시간 동안 받은 데이터가 없으면 끊긴 것으로 본다.
    std::chrono::seconds aliveTime{0};
    // 끊긴 상대도 한동안 보이도록 이 시간이 지난 뒤에 목록에서 뺀다.
    std::chrono::seconds keepTime{0};
    std::size_t maxSessions = 0;
};

struct KLogConfig final
{
    spdlog::level::level_enum level = spdlog::level::info;
};
} // namespace KDrone
