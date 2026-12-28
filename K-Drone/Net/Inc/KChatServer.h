#pragma once

namespace KDrone
{
class KSession;
class KSocket;

// 클라이언트 하나와 한 줄씩 주고받는 TCP 채팅 서버. 받은 메시지는 로그로 보여준다.
class KChatServer final
{
public:
    KChatServer() = default;
    KChatServer(const KChatServer &) = delete;
    KChatServer &operator=(const KChatServer &) = delete;
    KChatServer(KChatServer &&) = delete;
    KChatServer &operator=(KChatServer &&) = delete;

    void Start(const KSocket &listenSocket);
    void Stop();

    [[nodiscard]] bool Send(const std::string_view message);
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
