#include "KApp.h"
#include "KCmd.h"
#include "KDefine.h"

#include <spdlog/sinks/sink.h>
#include <spdlog/spdlog.h>

namespace KDrone
{
// 전역이라 서버가 켜질 때 정해진다.
static const std::chrono::steady_clock::time_point startTime = std::chrono::steady_clock::now();

static KCmdItem sysGroup("sys", "버전, 서버 상태, 화면 로그, 종료");

K_RELEASE_COMMAND(sys, version, "", "서버 버전 보기")
{
    KCmd::Printf("%s\n  Pi5 Control Server v%s\n", K_BANNER, K_CONTROL_SERVER_VERSION);
    return true;
}

K_RELEASE_COMMAND(sys, status, "", "서버 상태 보기")
{
    const std::chrono::hh_mm_ss uptime{
        std::chrono::duration_cast<std::chrono::seconds>(std::chrono::steady_clock::now() - startTime)};
    KCmd::Printf("실행 시간 %ld시간 %ld분 %ld초\n", static_cast<long>(uptime.hours().count()),
                 static_cast<long>(uptime.minutes().count()), static_cast<long>(uptime.seconds().count()));
    return true;
}

K_RELEASE_COMMAND(sys, log, "[on|off]", "화면 로그 켜기/끄기, 꺼도 경고와 파일 로그는 남음")
{
    const std::string_view mode = KCmd::NextWord(args);
    if (mode != "on" && mode != "off")
    {
        return false;
    }
    // KLogger가 화면을 첫 번째 출력으로 넣는다. 꺼도 WARN 이상은 나오게 한다.
    spdlog::default_logger()->sinks().front()->set_level(mode == "on" ? spdlog::level::trace : spdlog::level::warn);
    KCmd::Printf("화면 로그를 %s\n", mode == "on" ? "켰습니다." : "껐습니다.");
    return true;
}

// 로그인 없는 대시보드에서도 실행되므로 Debug 빌드에만 둔다.
K_COMMAND(sys, quit, "", "서버 종료")
{
    KApp::Stop();
    KCmd::Printf("서버를 종료합니다.\n");
    return true;
}
} // namespace KDrone
