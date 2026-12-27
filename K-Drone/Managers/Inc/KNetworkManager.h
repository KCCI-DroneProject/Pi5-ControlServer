#pragma once

#include "KChatServer.h"
#include "KSingleton.h"

namespace KDrone
{
// 서버의 통신을 켜고 끈다.
class KNetworkManager final : public KSingleton<KNetworkManager>
{
public:
    [[nodiscard]] bool Init() override;
    void Deinit() override;

    [[nodiscard]] KChatServer &GetChatServer();

private:
    K_DECLARE_SINGLETON(KNetworkManager);

    KChatServer chatServer;
};
} // namespace KDrone
