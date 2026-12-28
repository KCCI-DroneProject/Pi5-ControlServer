#pragma once

#include "KDefine.h"
#include "KServerConfig.h"
#include "KSingleton.h"

namespace KDrone
{
class KDataManager final : public KSingleton<KDataManager>
{
public:
    [[nodiscard]] bool Init() override;
    void Deinit() override {}

    [[nodiscard]] const KServerConfig &GetDroneConfig() const { return droneConfig; }
    [[nodiscard]] const KServerConfig &GetWebConfig() const { return webConfig; }

private:
    K_DECLARE_SINGLETON(KDataManager);

    KServerConfig droneConfig{KProtocol::UDP, SERVER_ADDRESS, SERVER_PORT};
    KServerConfig webConfig{KProtocol::TCP, SERVER_ADDRESS, WEB_PORT};
};
} // namespace KDrone
