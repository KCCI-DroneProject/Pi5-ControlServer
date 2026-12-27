#include "KApp.h"
#include "KLogger.h"

int main()
{
    KLOG_INFO("서버를 시작합니다.");

    KDrone::KApp app;
    if (!app.Init())
    {
        KLOG_ERROR("초기화에 실패해 서버를 종료합니다.");
        return 1;
    }

    app.Run();

    KLOG_INFO("서버를 종료합니다.");
    app.Deinit();
    return 0;
}
