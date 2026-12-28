#pragma once

#include "KSocket.h"

namespace KDrone
{
// 연결 하나. 한 줄씩 주고받고, 서로 빈 줄(하트비트)을 보내 살아 있는지 확인한다.
// Send(), Disconnect(), GetAddress()는 어느 스레드에서 불러도 되고, 나머지는 poll()을 도는 스레드에서만 부른다.
class KSession final
{
public:
    explicit KSession(KSocket connected);
    KSession(const KSession &) = delete;
    KSession &operator=(const KSession &) = delete;
    KSession(KSession &&) = delete;
    KSession &operator=(KSession &&) = delete;

    // 줄바꿈을 붙여 보낸다. 실패하면 연결을 끊고 false다.
    [[nodiscard]] bool Send(const std::string_view message) const;
    void Disconnect() const { socket.Shutdown(); }
    [[nodiscard]] const std::string &GetAddress() const { return address; }

    // 받은 메시지를 messages 뒤에 붙인다. 연결이 끝났으면 false이고 원인은 errno에 남는다. (상대가 끊었으면 0)
    [[nodiscard]] bool Receive(std::vector<std::string> &messages);
    // 때가 되면 하트비트를 보낸다. 1초보다 자주 부른다. 상대의 응답이 끊겼으면 false다.
    [[nodiscard]] bool Update();
    [[nodiscard]] int GetSocketFd() const { return socket.GetSocketFd(); }

private:
    KSocket socket;
    std::string address;
    std::string received;
    std::chrono::steady_clock::time_point lastReceived;
    std::chrono::steady_clock::time_point lastHeartbeat;
};
} // namespace KDrone
