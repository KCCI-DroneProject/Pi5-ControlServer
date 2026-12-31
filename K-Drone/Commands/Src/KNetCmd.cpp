#include "KCmd.h"
#include "KNetworkManager.h"
#include "KNetworkUtil.h"

namespace KDrone
{
// 이 시간 동안 받은 데이터가 없으면 끊긴 것으로 본다.
constexpr std::chrono::seconds CLIENT_ALIVE_TIME{3};

static KCmdItem netGroup("net", "서버 주소, 포트, 프로토콜 설정, 접속자");

static void PrintConfig()
{
    const KServerConfig &config = KNetworkManager::GetInstance().GetDroneServer().GetConfig();
    const KServerConfig &webConfig = KNetworkManager::GetInstance().GetWebServer().GetConfig();
    KCmd::Printf("%s: %s %s:%u\n", config.name.c_str(), GetProtocolName(config.protocol), config.address.c_str(),
                 static_cast<unsigned>(config.port));
    KCmd::Printf("%s: http://%s:%u\n", webConfig.name.c_str(), webConfig.address.c_str(),
                 static_cast<unsigned>(webConfig.port));
}

K_RELEASE_COMMAND(net, status, "", "서버 설정 보기")
{
    PrintConfig();
    return true;
}

K_RELEASE_COMMAND(net, clients, "", "최근 1분 안에 데이터를 보낸 드론과 브라우저 보기")
{
    const std::vector<KClientInfo> clients = KNetworkManager::GetInstance().GetClients();
    if (clients.empty())
    {
        KCmd::Printf("접속자가 없습니다.\n");
    }

    const std::chrono::steady_clock::time_point now = std::chrono::steady_clock::now();
    for (const KClientInfo &client : clients)
    {
        const std::chrono::duration<double> elapsed = now - client.lastReceived;
        KCmd::Printf("%s %s: %s (%.1f초 전)\n", client.type == KClientType::DRONE ? "드론" : "웹",
                     client.address.c_str(), elapsed < CLIENT_ALIVE_TIME ? "연결됨" : "끊김", elapsed.count());
    }
    return true;
}

K_RELEASE_COMMAND(net, set, "<udp|tcp> <ip> <port>", "드론 서버 설정을 바꾸고 다시 열기, 재시작하면 config.yaml 값으로 돌아감")
{
    const std::string_view protocol = KCmd::NextWord(args);
    const std::string address(KCmd::NextWord(args));
    const std::string_view portText = KCmd::NextWord(args);

    // 잘못 입력했을 때 열려 있는 서버를 끊지 않도록 먼저 모두 확인한다.
    sockaddr_in parsedAddress{};
    std::uint16_t port = 0;
    const char *const portEnd = portText.data() + portText.size();
    const std::from_chars_result result = std::from_chars(portText.data(), portEnd, port);
    if ((protocol != "udp" && protocol != "tcp") || !KNetworkUtil::ParseAddress(address, port, parsedAddress) ||
        result.ec != std::errc() || result.ptr != portEnd || port == 0 || !args.empty())
    {
        return false;
    }

    const KProtocol newProtocol = protocol == "tcp" ? KProtocol::TCP : KProtocol::UDP;
    KNetworkManager &networkManager = KNetworkManager::GetInstance();
    const std::string &name = networkManager.GetDroneServer().GetConfig().name;
    if (!networkManager.SetDroneConfig({name, newProtocol, address, port}))
    {
        KCmd::Printf("서버를 열지 못했습니다. 원인은 로그를 확인하세요.\n");
    }
    PrintConfig();
    return true;
}
} // namespace KDrone
