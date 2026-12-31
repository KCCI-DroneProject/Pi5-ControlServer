#include "KWebServer.h"

#include "KConfig.h"
#include "KDefine.h"
#include "KLogger.h"
#include "KNetworkManager.h"
#include "KPath.h"

namespace KDrone
{
constexpr std::size_t MAX_REQUEST_BYTES = 8192;

static std::string FormatResponse(const std::string_view status, const std::string_view contentType,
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

static std::string MakePageResponse()
{
    const std::ifstream file(KPath::GetWebPagePath());
    std::ostringstream page;
    page << file.rdbuf();

    std::string response;
    if (!file || !page)
    {
        KLOG_WARN("대시보드 페이지를 읽지 못했습니다: %s", KPath::GetWebPagePath().c_str());
        response = FormatResponse("500 Internal Server Error", "text/plain", "페이지를 읽지 못했습니다.\n");
    }
    else
    {
        response = FormatResponse("200 OK", "text/html", page.str());
    }
    return response;
}

void KWebServer::Init()
{
    config = KConfig::GetInstance().GetWebConfig().server;
}

void KWebServer::OnSocketReady(const int socketFd)
{
    if (socketFd == serverSocket.GetSocketFd())
    {
        OnConnect();
        return;
    }

    KClient &client = clients.at(socketFd);
    const bool isConnected = client.response.empty() ? OnReceive(client) : SendResponse(client);
    if (!isConnected)
    {
        clients.erase(socketFd);
    }
}

void KWebServer::Update()
{
    const std::chrono::steady_clock::time_point now = std::chrono::steady_clock::now();
    const std::chrono::seconds clientTimeout = KConfig::GetInstance().GetWebConfig().clientTimeout;
    std::erase_if(clients, [now, clientTimeout](const auto &item)
                  { return now - item.second.connectedAt >= clientTimeout; });
}

void KWebServer::OnConnect()
{
    KSocket accepted = AcceptClient();
    if (!accepted.IsValid() || clients.size() >= KConfig::GetInstance().GetWebConfig().maxClients)
    {
        return;
    }

    KClient &client = clients[accepted.GetSocketFd()];
    client.socket = std::move(accepted);
    client.connectedAt = std::chrono::steady_clock::now();
}

bool KWebServer::OnReceive(KClient &client)
{
    std::array<char, 1024> buffer;
    const ssize_t size = client.socket.Receive(buffer);
    if (size < 0)
    {
        return errno == EAGAIN || errno == EINTR;
    }

    if (size == 0)
    {
        return false;
    }

    // 브라우저는 요청마다 포트가 바뀌므로 IP로만 구분한다.
    const std::string address = client.socket.GetPeerAddress();
    KNetworkManager::GetInstance().OnReceived(KClientType::WEB, address.substr(0, address.find(':')));

    // 요청은 나뉘어 올 수 있으므로 헤더의 끝인 빈 줄이 올 때까지 모은다.
    client.request.append(buffer.data(), static_cast<std::size_t>(size));
    if (client.request.size() > MAX_REQUEST_BYTES)
    {
        return false;
    }

    if (client.request.find("\r\n\r\n") == std::string::npos)
    {
        return true;
    }

    client.response = MakeResponse(client.request);
    const bool isConnected = SendResponse(client);
    return isConnected;
}

bool KWebServer::SendResponse(KClient &client)
{
    while (client.sentSize < client.response.size())
    {
        const std::string_view remaining = std::string_view(client.response).substr(client.sentSize);
        const ssize_t sent = client.socket.Send(remaining);
        if (sent < 0)
        {
            if (errno != EAGAIN && errno != EINTR)
            {
                return false;
            }
            // 전송 버퍼가 찼으므로 다시 보낼 수 있을 때 이어서 보낸다.
            const bool isModified = epoll.Modify(client.socket.GetSocketFd(), EPOLLOUT);
            return isModified;
        }
        client.sentSize += static_cast<std::size_t>(sent);
    }
    return false;
}

std::string KWebServer::MakeResponse(const std::string_view request) const
{
    // 첫 줄은 "GET /api/status HTTP/1.1" 형식이다.
    const std::string_view line = request.substr(0, request.find("\r\n"));
    const std::size_t methodEnd = line.find(' ');
    std::string response;
    if (methodEnd == std::string_view::npos)
    {
        response = FormatResponse("400 Bad Request", "text/plain", "잘못된 요청입니다.\n");
        return response;
    }

    if (line.substr(0, methodEnd) != "GET")
    {
        response = FormatResponse("405 Method Not Allowed", "text/plain", "GET만 지원합니다.\n");
        return response;
    }

    std::string_view path = line.substr(methodEnd + 1);
    path = path.substr(0, path.find_first_of(" ?"));
    if (path == "/api/status")
    {
        response = FormatResponse("200 OK", "application/json", MakeStatusJson());
    }
    else if (path == "/")
    {
        response = MakePageResponse();
    }
    else
    {
        response = FormatResponse("404 Not Found", "text/plain", "없는 페이지입니다.\n");
    }
    return response;
}

std::string KWebServer::MakeStatusJson() const
{
    const KDroneStatus status = KNetworkManager::GetInstance().GetDroneServer().GetStatus();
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
        status.packetCount, status.byteCount, lastPacket, KConfig::GetInstance().GetWebConfig().fileServer);
    return json;
}
} // namespace KDrone
