#pragma once

#include "KSocket.h"

namespace KDrone
{
// 클라이언트 하나와 한 줄씩 주고받는 TCP 채팅 서버. 받은 메시지는 로그로 보여준다.
class KChatServer final
{
public:
    // 명령(Commands)에서도 같은 서버를 쓴다.
    [[nodiscard]] static KChatServer &GetInstance();
    KChatServer(const KChatServer &) = delete;
    KChatServer &operator=(const KChatServer &) = delete;
    KChatServer(KChatServer &&) = delete;
    KChatServer &operator=(KChatServer &&) = delete;

    [[nodiscard]] bool Start(const std::uint16_t port);
    void Stop();

    // 연결된 클라이언트가 없거나 보내지 못하면 false다. 어느 스레드에서 불러도 된다.
    [[nodiscard]] bool Send(const std::string_view message);
    // 연결된 클라이언트의 주소. 없으면 빈 문자열
    [[nodiscard]] std::string GetClientAddress();

private:
    KChatServer() = default;

    void Run(const std::stop_token stopToken);
    void OnConnect();
    void OnReceive();
    void OnDisconnect();
    [[nodiscard]] std::shared_ptr<const KSocket> GetClient();

    KSocket server;
    std::string received;

    // Send()가 보내는 도중에 연결이 끊겨도 소켓이 먼저 닫히지 않게 shared_ptr로 나눠 갖는다.
    std::mutex clientMutex;
    std::shared_ptr<const KSocket> client;

    std::jthread thread;
};
} // namespace KDrone
