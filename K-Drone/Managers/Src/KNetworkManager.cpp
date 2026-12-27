#include "KNetworkManager.h"

#include "KDefine.h"

namespace KDrone
{
bool KNetworkManager::Init()
{
    return chatServer.Start(CHAT_PORT);
}

void KNetworkManager::Deinit()
{
    chatServer.Stop();
}

KChatServer &KNetworkManager::GetChatServer()
{
    return chatServer;
}
} // namespace KDrone
