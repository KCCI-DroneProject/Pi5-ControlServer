#pragma once

#include "KServerConfig.h"
#include "KSingleton.h"

namespace KDrone
{
class KDataManager final : public KSingleton<KDataManager>
{
public:
    [[nodiscard]] bool Init() override;
    void Deinit() override {}

    [[nodiscard]] const KDroneConfig &GetDroneConfig() const { return droneConfig; }
    [[nodiscard]] const KWebConfig &GetWebConfig() const { return webConfig; }

private:
    K_DECLARE_SINGLETON(KDataManager);

    KDroneConfig droneConfig;
    KWebConfig webConfig;
};
} // namespace KDrone
