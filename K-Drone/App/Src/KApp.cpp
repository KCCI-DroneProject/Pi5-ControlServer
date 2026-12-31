#include "KApp.h"

#include "KConsole.h"
#include "KDataManager.h"
#include "KDroneServer.h"
#include "KLogger.h"
#include "KWebServer.h"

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
    if (!KDataManager::GetInstance().Init())
    {
        return false;
    }

    if (!KDroneServer::GetInstance().Init())
    {
        return false;
    }

    if (!KWebServer::GetInstance().Init())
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

    // 웹서버가 드론 서버의 상태를 읽으므로 먼저 닫는다.
    KWebServer::GetInstance().Deinit();
    KDroneServer::GetInstance().Deinit();
    KDataManager::GetInstance().Deinit();

    initialized = false;
}

bool KApp::Run()
{
    if (!initialized)
    {
        return false;
    }

    if (!KDroneServer::GetInstance().Open())
    {
        return false;
    }

    if (!KWebServer::GetInstance().Open())
    {
        KLOG_WARN("대시보드 없이 계속합니다.");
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
