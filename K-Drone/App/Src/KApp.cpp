#include "KApp.h"

#include "KConfig.h"
#include "KConsole.h"
#include "KLogger.h"
#include "KNetworkManager.h"
#include "KSessionManager.h"

namespace KDrone
{
KApp::~KApp()
{
    Deinit();
}

bool KApp::Init()
{
    if (initialized)
    {
        return true;
    }

    // 다른 매니저가 설정을 가져다 쓰므로 가장 먼저 읽는다.
    if (!KConfig::GetInstance().Init())
    {
        return false;
    }

    SetLogLevel(KConfig::GetInstance().GetLogConfig().level);

    // 네트워크 스레드가 접속자를 등록하므로 먼저 준비한다.
    if (!KSessionManager::GetInstance().Init())
    {
        return false;
    }

    if (!KNetworkManager::GetInstance().Init())
    {
        return false;
    }

    initialized = true;
    return true;
}

void KApp::Deinit()
{
    if (!initialized)
    {
        return;
    }

    KNetworkManager::GetInstance().Deinit();
    KSessionManager::GetInstance().Deinit();
    KConfig::GetInstance().Deinit();

    initialized = false;
}

bool KApp::Run()
{
    if (!initialized)
    {
        return false;
    }

    if (!KNetworkManager::GetInstance().Open())
    {
        return false;
    }

    KConsole console;
    while (!stopRequested)
    {
        console.Update();
    }
    return true;
}

void KApp::Stop()
{
    stopRequested = true;
}
} // namespace KDrone
