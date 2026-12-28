#include "KSession.h"

namespace KDrone
{
namespace
{
constexpr std::chrono::seconds HEARTBEAT_PERIOD{1};
// 하트비트를 연달아 놓쳤을 때만 끊도록 주기보다 넉넉하게 잡는다.
constexpr std::chrono::seconds RECEIVE_TIMEOUT{3};
constexpr std::size_t MAX_MESSAGE_BYTES = 1024;
} // namespace

KSession::KSession(KSocket connected)
    : socket(std::move(connected)), address(socket.GetPeerAddress()), lastReceived(std::chrono::steady_clock::now()),
      lastHeartbeat(lastReceived)
{
}

bool KSession::Send(const std::string_view message) const
{
    if (!socket.Send(std::format("{}\n", message)))
    {
        // 메시지가 중간에 잘렸을 수 있으므로 이어서 쓰지 않고 연결을 끊는다.
        Disconnect();
        return false;
    }
    return true;
}

void KSession::Disconnect() const
{
    socket.Shutdown();
}

const std::string &KSession::GetAddress() const
{
    return address;
}

bool KSession::Receive(std::vector<std::string> &messages)
{
    std::array<char, 1024> buffer;
    const ssize_t size = socket.Receive(buffer);
    if (size < 0)
    {
        return errno == EAGAIN || errno == EINTR;
    }
    if (size == 0)
    {
        errno = 0;
        return false;
    }
    lastReceived = std::chrono::steady_clock::now();

    // TCP는 메시지 경계를 지켜주지 않으므로 줄바꿈이 올 때까지 모은다.
    received.append(buffer.data(), static_cast<std::size_t>(size));
    for (std::size_t end = received.find('\n'); end != std::string::npos; end = received.find('\n'))
    {
        // 빈 줄은 하트비트다.
        if (end > 0)
        {
            messages.push_back(received.substr(0, end));
        }
        received.erase(0, end + 1);
    }

    if (received.size() > MAX_MESSAGE_BYTES)
    {
        errno = EMSGSIZE;
        return false;
    }
    return true;
}

bool KSession::Update()
{
    const std::chrono::steady_clock::time_point now = std::chrono::steady_clock::now();
    if (now - lastReceived >= RECEIVE_TIMEOUT)
    {
        return false;
    }
    if (now - lastHeartbeat >= HEARTBEAT_PERIOD)
    {
        lastHeartbeat = now;
        // 실패하면 연결이 끊기고, 다음 Receive()가 false로 알려준다.
        [[maybe_unused]] const bool isSent = Send("");
    }
    return true;
}

int KSession::GetSocketFd() const
{
    return socket.GetSocketFd();
}
} // namespace KDrone
