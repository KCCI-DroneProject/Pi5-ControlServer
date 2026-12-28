#pragma once

#include "KDroneServer.h"
#include "KSingleton.h"
#include "KWebServer.h"

namespace KDrone
{
class KNetworkManager final : public KSingleton<KNetworkManager>
{
public:
    [[nodiscard]] bool Init() override { return true; }
    void Deinit() override;

    [[nodiscard]] bool OpenDroneServer();
    [[nodiscard]] bool OpenWebServer();

    [[nodiscard]] KDroneServer &GetDroneServer() { return droneServer; }
    [[nodiscard]] const KWebServer &GetWebServer() const { return webServer; }

private:
    K_DECLARE_SINGLETON(KNetworkManager);

    KDroneServer droneServer;
    KWebServer webServer{droneServer};
};
} // namespace KDrone
