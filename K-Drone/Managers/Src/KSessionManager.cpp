#include "KSessionManager.h"

namespace KDrone
{
// 끊긴 상대도 한동안 보이도록 이 시간이 지난 뒤에 목록에서 뺀다.
constexpr std::chrono::minutes SESSION_KEEP_TIME{1};
// UDP는 보낸 쪽 주소를 속일 수 있어 목록이 끝없이 늘지 않게 막는다.
constexpr std::size_t MAX_SESSIONS = 256;

void KSessionManager::Deinit()
{
    std::scoped_lock lock(mutex);
    sessions.clear();
}

void KSessionManager::Update(const KSessionType type, const std::string &address)
{
    const std::chrono::steady_clock::time_point now = std::chrono::steady_clock::now();
    std::scoped_lock lock(mutex);
    const auto found = sessions.find(address);
    if (found != sessions.end())
    {
        found->second.lastReceived = now;
        return;
    }

    RemoveOldSessions();
    if (sessions.size() < MAX_SESSIONS)
    {
        sessions[address] = {type, address, now};
    }
}

std::vector<KSession> KSessionManager::GetSessions()
{
    std::vector<KSession> result;
    {
        std::scoped_lock lock(mutex);
        RemoveOldSessions();
        for (const auto &[address, session] : sessions)
        {
            result.push_back(session);
        }
    }
    std::ranges::sort(result, {}, [](const KSession &session) { return std::tie(session.type, session.address); });
    return result;
}

void KSessionManager::RemoveOldSessions()
{
    const std::chrono::steady_clock::time_point now = std::chrono::steady_clock::now();
    std::erase_if(sessions, [now](const auto &item) { return now - item.second.lastReceived >= SESSION_KEEP_TIME; });
}
} // namespace KDrone
