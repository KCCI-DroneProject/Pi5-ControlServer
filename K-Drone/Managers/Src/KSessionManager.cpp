#include "KSessionManager.h"

#include "KConfig.h"

namespace KDrone
{
void KSessionManager::Deinit()
{
    std::scoped_lock lock(mutex);
    sessions.clear();
}

void KSessionManager::Update(const KSessionType type, const std::string &inAddress)
{
    const std::chrono::steady_clock::time_point now = std::chrono::steady_clock::now();
    std::scoped_lock lock(mutex);
    const auto found = sessions.find(inAddress);
    if (found != sessions.end())
    {
        found->second.lastReceived = now;
        return;
    }

    RemoveOldSessions();
    if (sessions.size() < KConfig::GetInstance().GetSessionConfig().maxSessions)
    {
        sessions[inAddress] = {type, inAddress, now};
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
    const std::chrono::seconds keepTime = KConfig::GetInstance().GetSessionConfig().keepTime;
    std::erase_if(sessions,
                  [now, keepTime](const auto &item) { return now - item.second.lastReceived >= keepTime; });
}
} // namespace KDrone
