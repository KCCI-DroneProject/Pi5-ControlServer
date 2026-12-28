#include "KDataManager.h"

#include "KLogger.h"
#include "KNetworkUtil.h"
#include "KPath.h"

#include <yaml-cpp/yaml.h>

namespace KDrone
{
namespace
{
// 값이 잘못되면 줄 번호가 담긴 YAML::Exception을 던진다.
KServerConfig ReadServerConfig(const YAML::Node &server)
{
    KServerConfig config;
    if (const YAML::Node protocol = server["protocol"])
    {
        const std::string name = protocol.as<std::string>();
        if (name != "udp" && name != "tcp")
        {
            throw YAML::Exception(protocol.Mark(), "protocol은 udp나 tcp여야 합니다");
        }
        config.protocol = name == "tcp" ? KProtocol::TCP : KProtocol::UDP;
    }

    if (const YAML::Node address = server["address"])
    {
        config.address = address.as<std::string>();
        sockaddr_in parsed{};
        if (!KNetworkUtil::ParseAddress(config.address, config.port, parsed))
        {
            throw YAML::Exception(address.Mark(), "address는 127.0.0.1 같은 IPv4 주소여야 합니다");
        }
    }

    if (const YAML::Node port = server["port"])
    {
        if (!YAML::convert<std::uint16_t>::decode(port, config.port) || config.port == 0)
        {
            throw YAML::Exception(port.Mark(), "port는 1~65535여야 합니다");
        }
    }
    return config;
}
} // namespace

bool KDataManager::Init()
{
    const std::string path = KPath::GetConfigPath().string();
    if (!std::filesystem::exists(path))
    {
        KLOG_WARN("설정 파일이 없어 기본값을 씁니다: %s", path.c_str());
        return true;
    }

    try
    {
        const YAML::Node root = YAML::LoadFile(path);
        if (const YAML::Node server = root["server"])
        {
            serverConfig = ReadServerConfig(server);
        }
    }
    catch (const std::exception &error)
    {
        KLOG_ERROR("설정 파일을 읽지 못했습니다: %s (%s)", error.what(), path.c_str());
        return false;
    }
    KLOG_INFO("설정 파일을 읽었습니다: %s", path.c_str());
    return true;
}
} // namespace KDrone
