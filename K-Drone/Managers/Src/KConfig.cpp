#include "KConfig.h"

#include "KLogger.h"
#include "KNetworkUtil.h"
#include "KPath.h"

#include <yaml-cpp/yaml.h>

namespace KDrone
{
constexpr int MAX_PORT = 65535;
constexpr int MAX_CLIENTS = 256;
constexpr int MAX_SECONDS = 3600;
constexpr int MAX_REQUEST_BYTES = 65536;
constexpr int MAX_SESSIONS = 4096;
constexpr int MAX_KEEPALIVE_COUNT = 100;

// 아래 함수들은 항목이 없거나 값이 잘못되면 줄 번호가 담긴 YAML::Exception을 던진다.

static YAML::Node FindValue(const YAML::Node &node, const char *const key)
{
    const YAML::Node found = node[key];
    if (!found)
    {
        throw YAML::Exception(node.Mark(), std::format("{} 항목이 없습니다", key));
    }
    return found;
}

static void ReadValue(const YAML::Node &node, const char *const key, std::string &value)
{
    const YAML::Node found = FindValue(node, key);
    value = found.as<std::string>();
    if (value.empty())
    {
        throw YAML::Exception(found.Mark(), std::format("{}는 비워 둘 수 없습니다", key));
    }
}

static void ReadValue(const YAML::Node &node, const char *const key, std::string &value,
                      bool (*const isValid)(const std::string &), const char *const example)
{
    ReadValue(node, key, value);
    if (!isValid(value))
    {
        throw YAML::Exception(node[key].Mark(), std::format("{}는 {} 같은 주소여야 합니다", key, example));
    }
}

static void ReadValue(const YAML::Node &node, const char *const key, KProtocol &value)
{
    const YAML::Node found = FindValue(node, key);
    const std::string text = found.as<std::string>();
    if (text != "udp" && text != "tcp")
    {
        throw YAML::Exception(found.Mark(), std::format("{}은 udp나 tcp여야 합니다", key));
    }
    value = text == "tcp" ? KProtocol::TCP : KProtocol::UDP;
}

static void ReadValue(const YAML::Node &node, const char *const key, spdlog::level::level_enum &value)
{
    const YAML::Node found = FindValue(node, key);
    const std::string text = found.as<std::string>();
    if (text != "debug" && text != "info" && text != "warn" && text != "error")
    {
        throw YAML::Exception(found.Mark(), std::format("{}은 debug, info, warn, error 중 하나여야 합니다", key));
    }
    value = spdlog::level::from_str(text);
}

template <typename T>
    requires std::constructible_from<T, int>
static void ReadValue(const YAML::Node &node, const char *const key, T &value, const int max)
{
    const YAML::Node found = FindValue(node, key);
    int number = 0;
    if (!YAML::convert<int>::decode(found, number) || number < 1 || number > max)
    {
        throw YAML::Exception(found.Mark(), std::format("{}는 1~{}여야 합니다", key, max));
    }
    value = T(number);
}

// 멤버 이름을 YAML 키로도 쓴다. 이름을 문자열로 바꾸는 일은 함수로 할 수 없어 매크로를 쓴다.
// 멤버의 타입에 맞는 ReadValue가 골라지고, 뒤의 인자는 그대로 넘어간다.
#define K_READ(node, config, key, ...) ReadValue(node, #key, (config).key __VA_OPT__(, ) __VA_ARGS__)

// 브라우저가 그대로 접속하고 JSON에도 들어가므로 주소에 쓰는 글자만 받는다.
static bool IsHttpAddress(const std::string &address)
{
    constexpr std::string_view PREFIX = "http://";
    constexpr std::string_view HOST_CHARACTERS = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789.-:";
    if (!address.starts_with(PREFIX))
    {
        return false;
    }

    const std::string_view host = std::string_view(address).substr(PREFIX.size());
    return !host.empty() && host.find_first_not_of(HOST_CHARACTERS) == std::string_view::npos;
}

static void ReadServerConfig(const YAML::Node &node, KServerConfig &config)
{
    K_READ(node, config, name);
    K_READ(node, config, protocol);
    K_READ(node, config, address, KNetworkUtil::IsIpAddress, "127.0.0.1");
    K_READ(node, config, port, MAX_PORT);
}

static void ReadDroneConfig(const YAML::Node &node, KDroneConfig &config)
{
    ReadServerConfig(node, config.server);
    K_READ(node, config, maxClients, MAX_CLIENTS);
    K_READ(node, config, keepaliveIdle, MAX_SECONDS);
    K_READ(node, config, keepaliveInterval, MAX_SECONDS);
    K_READ(node, config, keepaliveCount, MAX_KEEPALIVE_COUNT);
}

static void ReadWebConfig(const YAML::Node &node, KWebConfig &config)
{
    ReadServerConfig(node, config.server);
    if (config.server.protocol != KProtocol::TCP)
    {
        throw YAML::Exception(node["protocol"].Mark(), "web은 HTTP라 tcp만 쓸 수 있습니다");
    }
    K_READ(node, config, maxClients, MAX_CLIENTS);
    K_READ(node, config, clientTimeout, MAX_SECONDS);
    K_READ(node, config, maxRequestBytes, MAX_REQUEST_BYTES);
    K_READ(node, config, fileServer, IsHttpAddress, "http://10.10.16.76:8082");
}

static void ReadSessionConfig(const YAML::Node &node, KSessionConfig &config)
{
    K_READ(node, config, aliveTime, MAX_SECONDS);
    K_READ(node, config, keepTime, MAX_SECONDS);
    K_READ(node, config, maxSessions, MAX_SESSIONS);
}

static void ReadLogConfig(const YAML::Node &node, KLogConfig &config)
{
    K_READ(node, config, level);
}

bool KConfig::Init()
{
    const std::string path = KPath::GetConfigPath().string();
    try
    {
        const YAML::Node root = YAML::LoadFile(path);
        ReadDroneConfig(FindValue(root, "drone"), droneConfig);
        ReadWebConfig(FindValue(root, "web"), webConfig);
        ReadSessionConfig(FindValue(root, "session"), sessionConfig);
        ReadLogConfig(FindValue(root, "log"), logConfig);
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
