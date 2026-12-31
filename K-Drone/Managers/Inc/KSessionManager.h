#pragma once

#include "KNetworkType.h"
#include "KSingleton.h"

namespace KDrone
{
// 서버에 데이터를 보낸 상대 하나. 소켓은 KNetworkManager가 갖는다.
struct KSession final
{
    KSessionType type = KSessionType::DRONE;
    std::string address;
    std::chrono::steady_clock::time_point lastReceived;
};

// 누가 언제 마지막으로 데이터를 보냈는지 모은다. 모든 함수는 어느 스레드에서 불러도 된다.
class KSessionManager final : public KSingleton<KSessionManager>
{
public:
    [[nodiscard]] bool Init() override { return true; }
    void Deinit() override;

    // 데이터를 받을 때마다 부른다. 처음 온 주소면 새로 등록한다.
    void Update(const KSessionType type, const std::string &address);
    // 최근 1분 안에 데이터를 보낸 상대.
    [[nodiscard]] std::vector<KSession> GetSessions();

private:
    K_DECLARE_SINGLETON(KSessionManager);

    // mutex를 잡고 부른다.
    void RemoveOldSessions();

    std::mutex mutex;
    std::unordered_map<std::string, KSession> sessions; // 키는 주소
};
} // namespace KDrone
