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

// 값은 모두 config.yaml에서 읽는다. 멤버 이름이 곧 config.yaml의 키다.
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

    // 아래는 TCP일 때만 쓴다.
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
    // OTA 화면이 버전 목록을 읽을 Pi5-FileServer 주소.
    std::string fileServer;
};
} // namespace KDrone
