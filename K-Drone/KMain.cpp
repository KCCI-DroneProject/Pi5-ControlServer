#include "KApp.h"
#include "KDefine.h"
#include "KLogger.h"

int main()
{
    KLOG_INFO("%s\n  Pi5 Control Server v%s", KDrone::K_BANNER, KDrone::K_SERVER_VERSION);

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
