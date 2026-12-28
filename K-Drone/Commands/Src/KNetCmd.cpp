#include "KCmd.h"
#include "KDroneServer.h"
#include "KNetworkUtil.h"
#include "KWebServer.h"

namespace KDrone
{
static KCmdItem netGroup("net", "서버 주소, 포트, 프로토콜 설정");

static void PrintConfig()
{
    const KServerConfig &config = KDroneServer::GetInstance().GetConfig();
    const KServerConfig &webConfig = KWebServer::GetInstance().GetConfig();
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
    KDroneServer &droneServer = KDroneServer::GetInstance();
    if (!droneServer.SetConfig({droneServer.GetConfig().name, newProtocol, address, port}))
    {
        KCmd::Printf("서버를 열지 못했습니다. 원인은 로그를 확인하세요.\n");
    }
    PrintConfig();
    return true;
}
} // namespace KDrone
