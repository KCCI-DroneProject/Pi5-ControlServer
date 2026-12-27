#include "KChatServer.h"

#include "KLogger.h"

namespace KDrone
{
namespace
{
// 종료 요청을 확인하는 주기.
constexpr std::chrono::milliseconds POLL_TIMEOUT{200};
constexpr std::size_t MAX_MESSAGE_BYTES = 1024;
} // namespace

KChatServer &KChatServer::GetInstance()
{
    static KChatServer instance;
    return instance;
}

bool KChatServer::Start(const std::uint16_t port)
{
    server = KSocket::Listen(port);
    if (!server.IsValid())
    {
        KLOG_ERROR("채팅 포트 %u를 열지 못했습니다: %s", static_cast<unsigned>(port), std::strerror(errno));
        return false;
    }

    thread = std::jthread([this](const std::stop_token stopToken) { Run(stopToken); });
    KLOG_INFO("채팅 서버를 열었습니다. (포트 %u)", static_cast<unsigned>(port));
    return true;
}

void KChatServer::Stop()
{
    // 스레드에 종료를 요청하고 끝날 때까지 기다린 뒤 소켓을 닫는다.
    thread = std::jthread();
    OnDisconnect();
    server = KSocket();
}

bool KChatServer::Send(const std::string_view message)
{
    const std::shared_ptr<const KSocket> target = GetClient();
    if (target == nullptr)
    {
        return false;
    }
    if (!target->Send(std::format("{}\n", message)))
    {
        // 메시지가 중간에 잘렸을 수 있으므로 이어서 쓰지 않고 연결을 끊는다.
        target->Shutdown();
        return false;
    }
    return true;
}

std::string KChatServer::GetClientAddress()
{
    const std::shared_ptr<const KSocket> target = GetClient();
    return target == nullptr ? "" : target->GetPeerAddress();
}

void KChatServer::Run(const std::stop_token stopToken)
{
    while (!stopToken.stop_requested())
    {
        const std::shared_ptr<const KSocket> current = GetClient();
        // poll()은 번호가 음수인 항목을 건너뛴다.
        std::array<pollfd, 2> inputs{{{server.GetDescriptor(), POLLIN, 0},
                                      {current == nullptr ? -1 : current->GetDescriptor(), POLLIN, 0}}};
        const int ready = poll(inputs.data(), inputs.size(), static_cast<int>(POLL_TIMEOUT.count()));
        if (ready < 0 && errno != EINTR)
        {
            KLOG_ERROR("채팅 서버를 멈춥니다: %s", std::strerror(errno));
            return;
        }
        if (ready <= 0)
        {
            continue;
        }

        // 끊긴 연결을 먼저 정리해야 바로 다시 접속한 클라이언트를 받을 수 있다.
        if (inputs[1].revents != 0)
        {
            OnReceive();
        }
        if (inputs[0].revents != 0)
        {
            OnConnect();
        }
    }
}

void KChatServer::OnConnect()
{
    KSocket accepted = server.Accept();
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
        client = std::make_shared<const KSocket>(std::move(accepted));
    }
    KLOG_INFO("클라이언트가 접속했습니다: %s", address.c_str());
}

void KChatServer::OnReceive()
{
    std::array<char, 1024> buffer;
    const ssize_t size = GetClient()->Receive(buffer);
    if (size < 0 && (errno == EAGAIN || errno == EINTR))
    {
        return;
    }
    if (size <= 0)
    {
        OnDisconnect();
        return;
    }

    // TCP는 메시지 경계를 지켜주지 않으므로 줄바꿈이 올 때까지 모은다.
    received.append(buffer.data(), static_cast<std::size_t>(size));
    for (std::size_t end = received.find('\n'); end != std::string::npos; end = received.find('\n'))
    {
        std::string message = received.substr(0, end);
        received.erase(0, end + 1);
        // 상대가 보낸 제어 문자로 터미널이나 로그가 깨지지 않게 지운다.
        std::erase_if(message, [](const unsigned char character) { return std::iscntrl(character) != 0; });
        KLOG_INFO("클라이언트: %s", message.c_str());
    }

    if (received.size() > MAX_MESSAGE_BYTES)
    {
        KLOG_WARN("메시지가 너무 길어 연결을 끊습니다. (최대 %zu바이트)", MAX_MESSAGE_BYTES);
        OnDisconnect();
    }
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
    received.clear();
    KLOG_INFO("클라이언트 연결이 끝났습니다.");
}

std::shared_ptr<const KSocket> KChatServer::GetClient()
{
    std::scoped_lock lock(clientMutex);
    return client;
}
} // namespace KDrone
