#include "KHttp.h"

namespace KDrone
{
constexpr std::string_view HEADER_END = "\r\n\r\n";

bool KHttp::IsComplete(const std::string_view inRequest)
{
    if (inRequest.find(HEADER_END) == std::string_view::npos)
    {
        return false;
    }

    const std::string_view lengthText = FindHeader(inRequest, "Content-Length");
    std::size_t length = 0;
    std::from_chars(lengthText.data(), lengthText.data() + lengthText.size(), length);
    const std::string_view body = GetBody(inRequest);
    return body.size() >= length;
}

bool KHttp::ParseRequest(const std::string_view inRequest, std::string_view &outMethod, std::string_view &outPath)
{
    const std::string_view line = inRequest.substr(0, inRequest.find("\r\n"));
    const std::size_t methodEnd = line.find(' ');
    if (methodEnd == std::string_view::npos)
    {
        return false;
    }

    outMethod = line.substr(0, methodEnd);
    outPath = line.substr(methodEnd + 1);
    outPath = outPath.substr(0, outPath.find_first_of(" ?"));
    return true;
}

std::string_view KHttp::FindHeader(const std::string_view inRequest, const std::string_view inName)
{
    std::string_view lines = inRequest.substr(0, inRequest.find(HEADER_END));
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
        if (nameEnd != inName.size() || strncasecmp(line.data(), inName.data(), inName.size()) != 0)
        {
            continue;
        }

        std::string_view value = line.substr(nameEnd + 1);
        value.remove_prefix(std::min(value.find_first_not_of(" \t"), value.size()));
        return value;
    }
}

std::string_view KHttp::GetBody(const std::string_view inRequest)
{
    const std::size_t headerEnd = inRequest.find(HEADER_END);
    if (headerEnd == std::string_view::npos)
    {
        return {};
    }
    return inRequest.substr(headerEnd + HEADER_END.size());
}

std::string KHttp::FormatResponse(const std::string_view inStatus, const std::string_view inContentType,
                                  const std::string_view inBody)
{
    const std::string response = std::format("HTTP/1.1 {}\r\n"
                                             "Content-Type: {}; charset=utf-8\r\n"
                                             "Content-Length: {}\r\n"
                                             "Cache-Control: no-store\r\n"
                                             "X-Content-Type-Options: nosniff\r\n"
                                             "Connection: close\r\n"
                                             "\r\n"
                                             "{}",
                                             inStatus, inContentType, inBody.size(), inBody);
    return response;
}
} // namespace KDrone
