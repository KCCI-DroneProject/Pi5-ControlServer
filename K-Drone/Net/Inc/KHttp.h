#pragma once

namespace KDrone
{
// HTTP 요청 읽기와 응답 만들기. 소켓은 다루지 않는다.
class KHttp final
{
public:
    KHttp() = delete;

    // 요청은 나뉘어 올 수 있다. 헤더와 Content-Length만큼의 본문까지 왔으면 true다.
    [[nodiscard]] static bool IsComplete(const std::string_view inRequest);
    // 첫 줄에서 메서드와 경로를 꺼낸다. "GET /api/status?a=1 HTTP/1.1"이면 "GET", "/api/status"다. 형식이 틀리면 false다.
    [[nodiscard]] static bool ParseRequest(const std::string_view inRequest, std::string_view &outMethod,
                                           std::string_view &outPath);
    // 이름의 대소문자는 구분하지 않는다. 없으면 빈 문자열이다.
    [[nodiscard]] static std::string_view FindHeader(const std::string_view inRequest, const std::string_view inName);
    [[nodiscard]] static std::string_view GetBody(const std::string_view inRequest);
    [[nodiscard]] static std::string FormatResponse(const std::string_view inStatus,
                                                    const std::string_view inContentType,
                                                    const std::string_view inBody);
};
} // namespace KDrone
