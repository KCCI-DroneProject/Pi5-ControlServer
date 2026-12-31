#include "KConfig.h"

#include "KDefine.h"
#include "KLogger.h"
#include "KPath.h"

#include <yaml-cpp/yaml.h>

namespace KDrone
{
// 아래 함수들은 항목이 없거나 값이 잘못되면 줄 번호가 담긴 YAML::Exception을 던진다.

static YAML::Node FindValue(const YAML::Node &inNode, const char *const inKey)
{
    const YAML::Node found = inNode[inKey];
    if (!found)
    {
        throw YAML::Exception(inNode.Mark(), std::format("{} 항목이 없습니다", inKey));
    }
    return found;
}

static void ReadValue(const YAML::Node &inNode, const char *const inKey, std::string &outValue)
{
    const YAML::Node found = FindValue(inNode, inKey);
    outValue = found.as<std::string>();
    if (outValue.empty())
    {
        throw YAML::Exception(found.Mark(), std::format("{}는 비워 둘 수 없습니다", inKey));
    }
}

static void ReadValue(const YAML::Node &inNode, const char *const inKey, std::string &outValue,
                      bool (*const isValid)(const std::string &), const char *const inExample)
{
    ReadValue(inNode, inKey, outValue);
    if (!isValid(outValue))
    {
        throw YAML::Exception(inNode[inKey].Mark(), std::format("{}는 {} 같은 주소여야 합니다", inKey, inExample));
    }
}

static void ReadValue(const YAML::Node &inNode, const char *const inKey, KProtocol &outValue)
{
    const YAML::Node found = FindValue(inNode, inKey);
    const std::string text = found.as<std::string>();
    if (text != "udp" && text != "tcp")
    {
        throw YAML::Exception(found.Mark(), std::format("{}은 udp나 tcp여야 합니다", inKey));
    }
    outValue = text == "tcp" ? KProtocol::TCP : KProtocol::UDP;
}

static void ReadValue(const YAML::Node &inNode, const char *const inKey, spdlog::level::level_enum &outValue)
{
    const YAML::Node found = FindValue(inNode, inKey);
    const std::string text = found.as<std::string>();
    if (text != "debug" && text != "info" && text != "warn" && text != "error")
    {
        throw YAML::Exception(found.Mark(), std::format("{}은 debug, info, warn, error 중 하나여야 합니다", inKey));
    }
    outValue = spdlog::level::from_str(text);
}

template <typename T>
    requires std::constructible_from<T, int>
static void ReadValue(const YAML::Node &inNode, const char *const inKey, T &outValue, const int max)
{
    const YAML::Node found = FindValue(inNode, inKey);
    int number = 0;
    if (!YAML::convert<int>::decode(found, number) || number < 1 || number > max)
    {
        throw YAML::Exception(found.Mark(), std::format("{}는 1~{}여야 합니다", inKey, max));
    }
    outValue = T(number);
}

template <typename T>
concept KHasFields = requires(T &config) { config.VisitFields([](const char *, auto &&...) {}); };

// 구조체에 K_CONFIG_FIELDS로 적은 멤버를 차례로 읽는다.
template <KHasFields T> 
static void ReadConfig(const YAML::Node &inNode, T &outConfig)
{
    outConfig.VisitFields(
        [&inNode]<typename TValue, typename... TRules>(const char *const key, TValue &value, const TRules &...rules)
        {
            if constexpr (KHasFields<TValue>)
            {
                // KServerConfig는 YAML에서 한 단계 들어가지 않고 같은 항목 안에 적는다.
                ReadConfig(inNode, value);
            }
            else
            {
                ReadValue(inNode, key, value, rules...);
            }
        });
}

bool KConfig::Init()
{
    const std::string path = KPath::GetConfigPath().string();
    try
    {
        const YAML::Node root = YAML::LoadFile(path);
        ReadConfig(FindValue(root, K_CONFIG_DRONE_KEY), droneConfig);
        ReadConfig(FindValue(root, K_CONFIG_WEB_KEY), webConfig);
        ReadConfig(FindValue(root, K_CONFIG_SESSION_KEY), sessionConfig);
        ReadConfig(FindValue(root, K_CONFIG_LOG_KEY), logConfig);

        if (webConfig.server.protocol != KProtocol::TCP)
        {
            throw YAML::Exception(root[K_CONFIG_WEB_KEY]["protocol"].Mark(), "web은 HTTP라 tcp만 쓸 수 있습니다");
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
