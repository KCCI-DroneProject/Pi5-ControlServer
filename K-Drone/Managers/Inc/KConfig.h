#pragma once

#include "KConfigType.h"
#include "KSingleton.h"

namespace KDrone
{
class KConfig final : public KSingleton<KConfig>
{
public:
    [[nodiscard]] bool Init() override;
    void Deinit() override {}

    [[nodiscard]] const KDroneConfig &GetDroneConfig() const { return droneConfig; }
    [[nodiscard]] const KWebConfig &GetWebConfig() const { return webConfig; }
    [[nodiscard]] const KSessionConfig &GetSessionConfig() const { return sessionConfig; }
    [[nodiscard]] const KLogConfig &GetLogConfig() const { return logConfig; }

private:
    K_DECLARE_SINGLETON(KConfig);

    KDroneConfig droneConfig;
    KWebConfig webConfig;
    KSessionConfig sessionConfig;
    KLogConfig logConfig;
};
} // namespace KDrone
