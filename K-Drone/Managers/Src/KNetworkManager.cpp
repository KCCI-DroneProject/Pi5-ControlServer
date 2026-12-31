#include "KNetworkManager.h"

#include "KLogger.h"

namespace KDrone
{
// 끊긴 상대도 한동안 보이도록 이 시간이 지난 뒤에 목록에서 뺀다.
constexpr std::chrono::minutes CLIENT_KEEP_TIME{1};
// UDP는 보낸 쪽 주소를 속일 수 있어 목록이 끝없이 늘지 않게 막는다.
constexpr std::size_t MAX_CLIENT_INFOS = 256;

bool KNetworkManager::Init()
{
    droneServer.Init();
    webServer.Init();
    return true;
}

void KNetworkManager::Deinit()
{
    // 웹 서버가 드론 서버의 상태를 읽으므로 먼저 닫는다.
    webServer.Close();
    droneServer.Close();
}

bool KNetworkManager::Open()
{
    if (!droneServer.Open())
    {
        return false;
    }

    if (!webServer.Open())
    {
        KLOG_WARN("대시보드 없이 계속합니다.");
    }
    return true;
}

void KNetworkManager::OnReceived(const KClientType type, const std::string &address)
{
    const std::chrono::steady_clock::time_point now = std::chrono::steady_clock::now();
    std::scoped_lock lock(clientsMutex);
    const auto found = clients.find(address);
    if (found != clients.end())
    {
        found->second.lastReceived = now;
        return;
    }

    RemoveOldClients();
    if (clients.size() < MAX_CLIENT_INFOS)
    {
        clients[address] = {type, address, now};
    }
}

std::vector<KClientInfo> KNetworkManager::GetClients()
{
    std::vector<KClientInfo> infos;
    {
        std::scoped_lock lock(clientsMutex);
        RemoveOldClients();
        for (const auto &[address, info] : clients)
        {
            infos.push_back(info);
        }
    }
    std::ranges::sort(infos, {}, [](const KClientInfo &info) { return std::tie(info.type, info.address); });
    return infos;
}

void KNetworkManager::RemoveOldClients()
{
    const std::chrono::steady_clock::time_point now = std::chrono::steady_clock::now();
    std::erase_if(clients, [now](const auto &item) { return now - item.second.lastReceived >= CLIENT_KEEP_TIME; });
}
} // namespace KDrone
