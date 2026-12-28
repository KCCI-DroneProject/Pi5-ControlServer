#include "KChatServer.h"

#include "KLogger.h"
#include "KSession.h"

namespace KDrone
{
namespace
{
// 종료 요청과 클라이언트의 하트비트를 확인하는 주기.
constexpr std::chrono::milliseconds POLL_TIMEOUT{200};

// 랜선이 빠지거나 Wi-Fi가 끊긴 상대를 25초쯤 뒤에 끊는다. (10초 뒤부터 5초 간격으로 3번 확인)
constexpr int KEEPALIVE_IDLE_SECONDS = 10;
constexpr int KEEPALIVE_INTERVAL_SECONDS = 5;
constexpr int KEEPALIVE_COUNT = 3;

bool SetOption(const int socketFd, const int level, const int name, const int value)
{
    return setsockopt(socketFd, level, name, &value, sizeof(value)) == 0;
}

KSocket AcceptClient(const KSocket &server)
{
    KSocket client(accept4(server.GetSocketFd(), nullptr, nullptr, SOCK_NONBLOCK | SOCK_CLOEXEC));
    if (!client.IsValid())
    {
        return {};
    }

    if (!SetOption(client.GetSocketFd(), SOL_SOCKET, SO_KEEPALIVE, 1) ||
        !SetOption(client.GetSocketFd(), IPPROTO_TCP, TCP_KEEPIDLE, KEEPALIVE_IDLE_SECONDS) ||
        !SetOption(client.GetSocketFd(), IPPROTO_TCP, TCP_KEEPINTVL, KEEPALIVE_INTERVAL_SECONDS) ||
        !SetOption(client.GetSocketFd(), IPPROTO_TCP, TCP_KEEPCNT, KEEPALIVE_COUNT))
    {
        return {};
    }
    return client;
}
} // namespace

void KChatServer::Start(const KSocket &listenSocket)
{
    server = &listenSocket;
    thread = std::jthread([this](const std::stop_token stopToken) { Run(stopToken); });
}

void KChatServer::Stop()
{
    // 스레드에 종료를 요청하고 끝날 때까지 기다린다.
    thread = std::jthread();
    OnDisconnect();
    server = nullptr;
}

bool KChatServer::Send(const std::string_view message)
{
    const std::shared_ptr<KSession> target = GetClient();
    return target != nullptr && target->Send(message);
}

std::string KChatServer::GetClientAddress()
{
    const std::shared_ptr<KSession> target = GetClient();
    return target == nullptr ? "" : target->GetAddress();
}

void KChatServer::Run(const std::stop_token stopToken)
{
    while (!stopToken.stop_requested())
    {
        const std::shared_ptr<KSession> current = GetClient();
        // poll()은 번호가 음수인 항목을 건너뛴다.
        std::array<pollfd, 2> inputs{{{server->GetSocketFd(), POLLIN, 0},
                                      {current == nullptr ? -1 : current->GetSocketFd(), POLLIN, 0}}};
        const int ready = poll(inputs.data(), inputs.size(), static_cast<int>(POLL_TIMEOUT.count()));
        if (ready < 0 && errno != EINTR)
        {
            KLOG_ERROR("채팅 서버를 멈춥니다: %s", std::strerror(errno));
            return;
        }

        // 끊긴 연결을 먼저 정리해야 바로 다시 접속한 클라이언트를 받을 수 있다.
        if (ready > 0 && inputs[1].revents != 0)
        {
            OnReceive();
        }

        // 받은 데이터를 먼저 처리해야 밀려 있던 하트비트를 놓친 것으로 보지 않는다.
        if (const std::shared_ptr<KSession> remaining = GetClient(); remaining != nullptr && !remaining->Update())
        {
            OnSignalLost();
        }

        if (ready > 0 && inputs[0].revents != 0)
        {
            OnConnect();
        }
    }
}

void KChatServer::OnConnect()
{
    KSocket accepted = AcceptClient(*server);
    if (!accepted.IsValid())
    {
        KLOG_WARN("접속을 받지 못했습니다: %s", std::strerror(errno));
        // 원인이 사라지지 않으면 poll()이 바로 깨어나므로 쉬지 않고 반복하는 것을 막는다.
        std::this_thread::sleep_for(POLL_TIMEOUT);
        return;
    }

    const std::string address = accepted.GetPeerAddress();
    if (GetClient() != nullptr)
    {
        KLOG_WARN("이미 대화 중이라 접속을 거절했습니다: %s", address.c_str());
        [[maybe_unused]] const bool isSent = accepted.Send("이미 다른 클라이언트와 대화 중입니다.\n");
        return;
    }

    {
        std::scoped_lock lock(clientMutex);
        client = std::make_shared<KSession>(std::move(accepted));
    }
    KLOG_INFO("클라이언트가 접속했습니다: %s", address.c_str());
}

void KChatServer::OnReceive()
{
    std::vector<std::string> messages;
    const bool isConnected = GetClient()->Receive(messages);
    const int error = errno;
    for (std::string &message : messages)
    {
        // 상대가 보낸 제어 문자로 터미널이나 로그가 깨지지 않게 지운다.
        std::erase_if(message, [](const unsigned char character) { return std::iscntrl(character) != 0; });
        KLOG_INFO("클라이언트: %s", message.c_str());
    }

    if (!isConnected)
    {
        if (error != 0)
        {
            KLOG_WARN("클라이언트 연결에 문제가 생겼습니다: %s", std::strerror(error));
        }
        OnDisconnect();
    }
}

void KChatServer::OnSignalLost()
{
    KLOG_WARN("클라이언트의 응답이 없어 연결을 끊습니다.");
    OnDisconnect();
}

void KChatServer::OnDisconnect()
{
    {
        std::scoped_lock lock(clientMutex);
        if (client == nullptr)
        {
            return;
        }
        client.reset();
    }
    KLOG_INFO("클라이언트 연결이 끝났습니다.");
}

std::shared_ptr<KSession> KChatServer::GetClient()
{
    std::scoped_lock lock(clientMutex);
    return client;
}
} // namespace KDrone
