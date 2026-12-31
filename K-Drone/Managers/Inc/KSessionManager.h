#pragma once

#include "KNetworkType.h"
#include "KSingleton.h"

namespace KDrone
{
// 누가 언제 마지막으로 데이터를 보냈는지 모은다. 모든 함수는 어느 스레드에서 불러도 된다.
class KSessionManager final : public KSingleton<KSessionManager>
{
public:
    [[nodiscard]] bool Init() override { return true; }
    void Deinit() override;

    void Update(const KSessionType type, const std::string &inAddress);
    [[nodiscard]] std::vector<KSession> GetSessions();

private:
    K_DECLARE_SINGLETON(KSessionManager);

    void RemoveOldSessions();

    std::mutex mutex;
    std::unordered_map<std::string, KSession> sessions; // 키는 주소
};
} // namespace KDrone
