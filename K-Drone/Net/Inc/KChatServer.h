#pragma once

#include "KSession.h"

namespace KDrone
{
// 클라이언트 하나와 한 줄씩 주고받는 TCP 채팅 서버. 받은 메시지는 로그로 보여준다.
class KChatServer final
{
public:
    KChatServer() = default;
    KChatServer(const KChatServer &) = delete;
    KChatServer &operator=(const KChatServer &) = delete;
    KChatServer(KChatServer &&) = delete;
    KChatServer &operator=(KChatServer &&) = delete;

    // listenSocket은 접속을 기다리는 TCP 소켓이다. 빌려 쓰므로 Stop()이 끝날 때까지 닫으면 안 된다.
    void Start(const KSocket &listenSocket);
    void Stop();

    // 연결된 클라이언트가 없거나 보내지 못하면 false다. 어느 스레드에서 불러도 된다.
    [[nodiscard]] bool Send(const std::string_view message);
    // 연결된 클라이언트의 주소. 없으면 빈 문자열
    [[nodiscard]] std::string GetClientAddress();

private:
    void Run(const std::stop_token stopToken);
    void OnConnect();
    void OnReceive();
    void OnSignalLost();
    void OnDisconnect();
    [[nodiscard]] std::shared_ptr<KSession> GetClient();

    const KSocket *server = nullptr;

    // Send()가 보내는 도중에 연결이 끊겨도 세션이 먼저 닫히지 않게 shared_ptr로 나눠 갖는다.
    std::mutex clientMutex;
    std::shared_ptr<KSession> client;

    std::jthread thread;
};
} // namespace KDrone
