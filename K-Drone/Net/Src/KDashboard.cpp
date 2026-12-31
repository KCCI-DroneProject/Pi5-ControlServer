#include "KDashboard.h"

#include "KCmd.h"
#include "KDefine.h"
#include "KHttp.h"
#include "KLogger.h"
#include "KNetworkType.h"
#include "KPath.h"

namespace KDrone
{
// 전역이라 서버가 켜질 때 정해진다.
static const std::chrono::steady_clock::time_point startTime = std::chrono::steady_clock::now();

static std::string MakePageResponse()
{
    const std::ifstream file(KPath::GetWebPagePath());
    std::ostringstream page;
    page << file.rdbuf();

    std::string response;
    if (!file || !page)
    {
        KLOG_WARN("대시보드 페이지를 읽지 못했습니다: %s", KPath::GetWebPagePath().c_str());
        response = KHttp::FormatResponse("500 Internal Server Error", "text/plain", "페이지를 읽지 못했습니다.\n");
    }
    else
    {
        response = KHttp::FormatResponse("200 OK", "text/html", page.str());
    }
    return response;
}

static std::string MakeStatusJson(const KDroneStatus &status, const std::string &fileServer)
{
    const std::chrono::steady_clock::time_point now = std::chrono::steady_clock::now();
    const std::chrono::milliseconds uptime = std::chrono::duration_cast<std::chrono::milliseconds>(now - startTime);

    // 문자열은 모두 버전이나 검사를 거친 주소라 따로 이스케이프하지 않는다.
    std::string lastPacket = "null";
    if (status.packetCount > 0)
    {
        const std::chrono::milliseconds elapsed =
            std::chrono::duration_cast<std::chrono::milliseconds>(now - status.lastReceived);
        lastPacket = std::format(R"({{"sender":"{}","elapsedMs":{}}})", status.lastSender, elapsed.count());
    }

    const std::string json = std::format(
        R"({{"version":"{}","uptimeMs":{},"protocol":"{}","address":"{}","packets":{},"bytes":{},"lastPacket":{},"fileServer":"{}"}})",
        K_CONTROL_SERVER_VERSION, uptime.count(), GetProtocolName(status.protocol), status.openAddress,
        status.packetCount, status.byteCount, lastPacket, fileServer);
    return json;
}

// 본문에 적힌 명령을 콘솔에 입력한 것처럼 실행한다.
static std::string MakeCommandResponse(const std::string_view request)
{
    // 다른 사이트가 이 페이지를 보는 사람의 브라우저로 명령을 보내지 못하게 한다. 브라우저가 아니면 Origin이 없다.
    const std::string_view origin = KHttp::FindHeader(request, "Origin");
    std::string response;
    if (!origin.empty() && origin != std::format("http://{}", KHttp::FindHeader(request, "Host")))
    {
        response = KHttp::FormatResponse("403 Forbidden", "text/plain", "다른 사이트에서 보낸 명령입니다.\n");
    }
    else
    {
        const std::string output = KCmd::Execute(KHttp::GetBody(request));
        response = KHttp::FormatResponse("200 OK", "text/plain", output);
    }
    return response;
}

std::string KDashboard::MakeResponse(const std::string_view request, const KDroneStatus &status,
                                     const std::string &fileServer)
{
    std::string_view method;
    std::string_view path;
    std::string response;
    if (!KHttp::ParseRequest(request, method, path))
    {
        response = KHttp::FormatResponse("400 Bad Request", "text/plain", "잘못된 요청입니다.\n");
    }
    else if (method == "POST" && path == "/api/command")
    {
        response = MakeCommandResponse(request);
    }
    else if (method != "GET")
    {
        response = KHttp::FormatResponse("405 Method Not Allowed", "text/plain", "지원하지 않는 메서드입니다.\n");
    }
    else if (path == "/api/status")
    {
        response = KHttp::FormatResponse("200 OK", "application/json", MakeStatusJson(status, fileServer));
    }
    else if (path == "/")
    {
        response = MakePageResponse();
    }
    else
    {
        response = KHttp::FormatResponse("404 Not Found", "text/plain", "없는 페이지입니다.\n");
    }
    return response;
}
} // namespace KDrone
