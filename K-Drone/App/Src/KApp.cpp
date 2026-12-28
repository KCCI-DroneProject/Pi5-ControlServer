#include "KApp.h"

#include "KDataManager.h"
#include "KDroneServer.h"
#include "KLogger.h"
#include "KWebServer.h"

namespace KDrone
{
constexpr std::chrono::milliseconds UPDATE_PERIOD{10};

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

    console.Stop();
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

    console.Start();

    std::chrono::steady_clock::time_point nextUpdate = std::chrono::steady_clock::now();
    while (!stopRequested)
    {
        Update();

        // 처리 시간과 무관하게 일정 주기를 유지하도록 절대 시각 기준으로 대기한다.
        nextUpdate += UPDATE_PERIOD;
        std::this_thread::sleep_until(nextUpdate);
    }
    return true;
}

void KApp::Stop()
{
    stopRequested = true;
}

void KApp::Update()
{
    // TODO: 주기 처리 로직.
}
} // namespace KDrone
