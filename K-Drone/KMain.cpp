#include "KApp.h"
#include "KLogger.h"

namespace
{
KDrone::KApp *signalTarget = nullptr;

// Ctrl+C와 docker stop으로 정상 종료한다. 시그널 안에서는 로그를 쓸 수 없어 종료 요청만 남긴다.
void OnStopSignal(const int)
{
    signalTarget->Stop();
}
} // namespace

int main()
{
    KLOG_INFO("서버를 시작합니다.");

    KDrone::KApp app;
    if (!app.Init())
    {
        KLOG_ERROR("초기화에 실패해 서버를 종료합니다.");
        return 1;
    }

    signalTarget = &app;
    std::signal(SIGINT, OnStopSignal);
    std::signal(SIGTERM, OnStopSignal);

    app.Run();

    // app이 사라진 뒤에 신호가 와도 접근하지 않게 되돌린다.
    std::signal(SIGINT, SIG_DFL);
    std::signal(SIGTERM, SIG_DFL);

    KLOG_INFO("서버를 종료합니다.");
    app.Deinit();
    return 0;
}
