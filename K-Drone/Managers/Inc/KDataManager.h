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

    [[nodiscard]] const KServerConfig &GetServerConfig() const { return serverConfig; }

private:
    K_DECLARE_SINGLETON(KDataManager);

    KServerConfig serverConfig;
};
} // namespace KDrone
