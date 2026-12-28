#include "KNetworkManager.h"

#include "KDataManager.h"

namespace KDrone
{
void KNetworkManager::Deinit()
{
    webServer.Close();
    droneServer.Close();
}

bool KNetworkManager::OpenDroneServer()
{
    const bool isOpened = droneServer.Open(KDataManager::GetInstance().GetDroneConfig());
    return isOpened;
}

bool KNetworkManager::OpenWebServer()
{
    const bool isOpened = webServer.Open(KDataManager::GetInstance().GetWebConfig());
    return isOpened;
}
} // namespace KDrone
