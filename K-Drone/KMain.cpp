#include "KApp.h"

int main()
{
    KDrone::KApp app;
    if (!app.Init())
    {
        // TODO
        // 로거로 에러 메시지 출력
        return 1;
    }

    app.Run();
    app.Deinit();
    return 0;
}
