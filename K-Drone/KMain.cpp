#include "KApp.h"
#include "KDefine.h"
#include "KLogger.h"

// 신호 처리 중에는 락을 잡는 함수(로그 등)를 부르면 멈출 수 있으므로 종료 요청만 남긴다.
static void OnStopSignal([[maybe_unused]] const int signalNumber)
{
    KDrone::KApp::Stop();
}

int main()
{
    // Ctrl+C(SIGINT)와 docker stop(SIGTERM)도 sys quit처럼 정리하고 끝나게 한다.
    std::signal(SIGINT, OnStopSignal);
    std::signal(SIGTERM, OnStopSignal);

    KLOG_INFO("%s\n  Pi5 Control Server v%s", KDrone::K_BANNER, KDrone::K_CONTROL_SERVER_VERSION);

    KDrone::KApp app;
    if (!app.Init())
    {
        KLOG_ERROR("초기화에 실패해 서버를 종료합니다.");
        return 1;
    }

    if (!app.Run())
    {
        KLOG_ERROR("서버를 열지 못해 종료합니다.");
        return 1;
    }

    KLOG_INFO("서버를 종료합니다.");
    app.Deinit();
    return 0;
}
