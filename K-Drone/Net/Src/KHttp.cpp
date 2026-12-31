#include "KHttp.h"

namespace KDrone
{
bool KHttp::IsComplete(const std::string_view request)
{
    const bool hasHeaderEnd = request.find("\r\n\r\n") != std::string_view::npos;
    return hasHeaderEnd;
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
