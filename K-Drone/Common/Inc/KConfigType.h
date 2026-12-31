#pragma once

#include "KNetworkUtil.h"

#include <spdlog/common.h>

// 구조체 안에 적으면 KConfig가 config.yaml에서 읽는다. 멤버 이름이 곧 키다.
// K_FIELD의 뒤쪽 인자는 값의 조건이다. 숫자는 최댓값(최솟값은 1), 주소는 검사 함수와 오류에 보여줄 예시를 적는다.
// 예: K_CONFIG_FIELDS(K_FIELD(name), K_FIELD(port, MAX_PORT))
#define K_FIELD(key, ...) visit(#key, key __VA_OPT__(, ) __VA_ARGS__)
#define K_CONFIG_FIELDS(...)                                                                                           \
    template <typename KVisitor> void VisitFields(KVisitor &&visit)                                                    \
    {                                                                                                                  \
        (__VA_ARGS__);                                                                                                 \
    }

namespace KDrone
{
constexpr int MAX_PORT = 65535;
constexpr int MAX_CLIENTS = 256;
constexpr int MAX_SECONDS = 3600;
constexpr int MAX_REQUEST_BYTES = 65536;
constexpr int MAX_SESSIONS = 4096;
constexpr int MAX_KEEPALIVE_COUNT = 100;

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

    K_CONFIG_FIELDS(K_FIELD(name), K_FIELD(protocol), K_FIELD(address, KNetworkUtil::IsIpAddress, "127.0.0.1"),
                    K_FIELD(port, MAX_PORT))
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

    K_CONFIG_FIELDS(K_FIELD(server), K_FIELD(maxClients, MAX_CLIENTS), K_FIELD(keepaliveIdle, MAX_SECONDS),
                    K_FIELD(keepaliveInterval, MAX_SECONDS), K_FIELD(keepaliveCount, MAX_KEEPALIVE_COUNT))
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

    K_CONFIG_FIELDS(K_FIELD(server), K_FIELD(maxClients, MAX_CLIENTS), K_FIELD(clientTimeout, MAX_SECONDS),
                    K_FIELD(maxRequestBytes, MAX_REQUEST_BYTES),
                    K_FIELD(fileServer, KNetworkUtil::IsHttpAddress, "http://10.10.16.76:8082"))
};

// 접속자 목록 설정. config.yaml의 session 항목이다.
struct KSessionConfig final
{
    // 이 시간 동안 받은 데이터가 없으면 끊긴 것으로 본다.
    std::chrono::seconds aliveTime{0};
    // 끊긴 상대도 한동안 보이도록 이 시간이 지난 뒤에 목록에서 뺀다.
    std::chrono::seconds keepTime{0};
    std::size_t maxSessions = 0;

    K_CONFIG_FIELDS(K_FIELD(aliveTime, MAX_SECONDS), K_FIELD(keepTime, MAX_SECONDS), K_FIELD(maxSessions, MAX_SESSIONS))
};

struct KLogConfig final
{
    spdlog::level::level_enum level = spdlog::level::info;

    K_CONFIG_FIELDS(K_FIELD(level))
};
} // namespace KDrone
