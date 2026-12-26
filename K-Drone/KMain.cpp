#include "KApp.h"
#include "KLogger.h"

int main()
{
    // app의 소멸자에서도 로그를 쓸 수 있도록 app보다 먼저 만든다.
    const KDrone::KLogger logger;
    KLOG_INFO("서버를 시작합니다.");

    KDrone::KApp app;
    if (!app.Init())
    {
        KLOG_ERROR("초기화에 실패해 서버를 종료합니다.");
        return 1;
    }

    app.Run();
    app.Deinit();
    return 0;
}
