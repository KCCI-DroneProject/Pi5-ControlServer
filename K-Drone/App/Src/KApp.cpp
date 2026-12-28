#include "KApp.h"

#include "KNetworkManager.h"

namespace KDrone
{
namespace
{
constexpr std::chrono::milliseconds UPDATE_PERIOD{10};
}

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

    // TODO: 통신·하드웨어 등 모듈 초기화. 실패 시 false를 반환한다.
    KNetworkManager &networkManager = KNetworkManager::GetInstance();
    if (!networkManager.Init())
    {
        return false;
    }
    if (!networkManager.OpenServerSocket())
    {
        return false;
    }

    console.Start();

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
    KNetworkManager::GetInstance().Deinit();

    initialized = false;
}

void KApp::Run()
{
    if (!initialized)
    {
        return;
    }

    std::chrono::steady_clock::time_point nextUpdate = std::chrono::steady_clock::now();
    while (!stopRequested)
    {
        Update();

        // 처리 시간과 무관하게 일정 주기를 유지하도록 절대 시각 기준으로 대기한다.
        nextUpdate += UPDATE_PERIOD;
        std::this_thread::sleep_until(nextUpdate);
    }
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
