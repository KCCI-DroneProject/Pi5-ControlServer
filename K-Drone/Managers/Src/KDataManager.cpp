#include "KDataManager.h"

#include "KLogger.h"
#include "KNetworkUtil.h"
#include "KPath.h"

#include <yaml-cpp/yaml.h>

namespace KDrone
{
constexpr int MAX_PORT = 65535;
constexpr int MAX_CLIENTS = 256;
constexpr int MAX_SECONDS = 3600;
constexpr int MAX_KEEPALIVE_COUNT = 100;

// 아래 Read 함수들은 없는 값은 그대로 두고, 값이 잘못되면 줄 번호가 담긴 YAML::Exception을 던진다.

template <typename T>
    requires std::constructible_from<T, int>
static void ReadNumber(const YAML::Node &node, const char *const key, const int max, T &value)
{
    const YAML::Node found = node[key];
    if (!found)
    {
        return;
    }

    int number = 0;
    if (!YAML::convert<int>::decode(found, number) || number < 1 || number > max)
    {
        throw YAML::Exception(found.Mark(), std::format("{}는 1~{}여야 합니다", key, max));
    }
    value = T(number);
}

static void ReadServerConfig(const YAML::Node &server, KServerConfig &config)
{
    if (const YAML::Node name = server["name"])
    {
        config.name = name.as<std::string>();
        if (config.name.empty())
        {
            throw YAML::Exception(name.Mark(), "name은 비워 둘 수 없습니다");
        }
    }

    if (const YAML::Node protocol = server["protocol"])
    {
        const std::string text = protocol.as<std::string>();
        if (text != "udp" && text != "tcp")
        {
            throw YAML::Exception(protocol.Mark(), "protocol은 udp나 tcp여야 합니다");
        }
        config.protocol = text == "tcp" ? KProtocol::TCP : KProtocol::UDP;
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

    ReadNumber(server, "port", MAX_PORT, config.port);
}

static void ReadDroneConfig(const YAML::Node &root, KDroneConfig &config)
{
    const YAML::Node drone = root["drone"];
    if (!drone)
    {
        return;
    }

    ReadServerConfig(drone, config.server);
    ReadNumber(drone, "maxClients", MAX_CLIENTS, config.maxClients);
    ReadNumber(drone, "keepaliveIdle", MAX_SECONDS, config.keepaliveIdle);
    ReadNumber(drone, "keepaliveInterval", MAX_SECONDS, config.keepaliveInterval);
    ReadNumber(drone, "keepaliveCount", MAX_KEEPALIVE_COUNT, config.keepaliveCount);
}

static void ReadWebConfig(const YAML::Node &root, KWebConfig &config)
{
    const YAML::Node web = root["web"];
    if (!web)
    {
        return;
    }

    ReadServerConfig(web, config.server);
    if (config.server.protocol != KProtocol::TCP)
    {
        throw YAML::Exception(web.Mark(), "web은 HTTP라 tcp만 쓸 수 있습니다");
    }
    ReadNumber(web, "maxClients", MAX_CLIENTS, config.maxClients);
    ReadNumber(web, "clientTimeout", MAX_SECONDS, config.clientTimeout);
}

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
        ReadDroneConfig(root, droneConfig);
        ReadWebConfig(root, webConfig);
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
