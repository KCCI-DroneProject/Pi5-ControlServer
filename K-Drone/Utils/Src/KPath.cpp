#include "KPath.h"

#include "KDefine.h"

namespace KDrone
{
std::filesystem::path KPath::GetRootPath()
{
    // 로거가 main 전에 부르므로 예외를 던지지 않는다. 실패하면 빈 경로라 현재 폴더 기준이 된다.
    std::error_code error;
    const std::filesystem::path executablePath = std::filesystem::read_symlink("/proc/self/exe", error);
    const std::filesystem::path rootPath = executablePath.parent_path();
    return rootPath;
}

std::filesystem::path KPath::GetLogPath()
{
    const std::filesystem::path logPath = GetRootPath() / K_LOG_FILE_PATH;
    return logPath;
}

std::filesystem::path KPath::GetConfigPath()
{
    const std::filesystem::path configPath = GetRootPath() / K_CONFIG_FILE_PATH;
    return configPath;
}

std::filesystem::path KPath::GetWebPagePath()
{
    const std::filesystem::path pagePath = GetRootPath() / K_WEB_PAGE_FILE_PATH;
    return pagePath;
}
} // namespace KDrone
