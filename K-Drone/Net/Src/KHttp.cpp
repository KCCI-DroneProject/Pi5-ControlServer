#include "KHttp.h"

namespace KDrone
{
constexpr std::string_view HEADER_END = "\r\n\r\n";

bool KHttp::IsComplete(const std::string_view request)
{
    if (request.find(HEADER_END) == std::string_view::npos)
    {
        return false;
    }

    const std::string_view lengthText = FindHeader(request, "Content-Length");
    std::size_t length = 0;
    std::from_chars(lengthText.data(), lengthText.data() + lengthText.size(), length);
    const std::string_view body = GetBody(request);
    return body.size() >= length;
}

bool KHttp::ParseRequest(const std::string_view request, std::string_view &method, std::string_view &path)
{
    const std::string_view line = request.substr(0, request.find("\r\n"));
    const std::size_t methodEnd = line.find(' ');
    if (methodEnd == std::string_view::npos)
    {
        return false;
    }

    method = line.substr(0, methodEnd);
    path = line.substr(methodEnd + 1);
    path = path.substr(0, path.find_first_of(" ?"));
    return true;
}

std::string_view KHttp::FindHeader(const std::string_view request, const std::string_view name)
{
    std::string_view lines = request.substr(0, request.find(HEADER_END));
    while (true)
    {
        // 첫 줄은 요청 줄이므로 건너뛴다.
        const std::size_t lineEnd = lines.find("\r\n");
        if (lineEnd == std::string_view::npos)
        {
            return {};
        }
        lines.remove_prefix(lineEnd + 2);

        const std::string_view line = lines.substr(0, lines.find("\r\n"));
        const std::size_t nameEnd = line.find(':');
        if (nameEnd != name.size() || strncasecmp(line.data(), name.data(), name.size()) != 0)
        {
            continue;
        }

        std::string_view value = line.substr(nameEnd + 1);
        value.remove_prefix(std::min(value.find_first_not_of(" \t"), value.size()));
        return value;
    }
}

std::string_view KHttp::GetBody(const std::string_view request)
{
    const std::size_t headerEnd = request.find(HEADER_END);
    if (headerEnd == std::string_view::npos)
    {
        return {};
    }
    return request.substr(headerEnd + HEADER_END.size());
}

std::string KHttp::FormatResponse(const std::string_view status, const std::string_view contentType,
                                  const std::string_view body)
{
    const std::string response = std::format("HTTP/1.1 {}\r\n"
                                             "Content-Type: {}; charset=utf-8\r\n"
                                             "Content-Length: {}\r\n"
                                             "Cache-Control: no-store\r\n"
                                             "X-Content-Type-Options: nosniff\r\n"
                                             "Connection: close\r\n"
                                             "\r\n"
                                             "{}",
                                             status, contentType, body.size(), body);
    return response;
}
} // namespace KDrone
