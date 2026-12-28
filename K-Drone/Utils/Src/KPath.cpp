#include "KPath.h"

#include "KDefine.h"

namespace KDrone
{
std::filesystem::path KPath::GetRootPath()
{
    // 로거가 main 전에 부르므로 예외를 던지지 않는다. 실패하면 빈 경로라 현재 폴더 기준이 된다.
    std::error_code error;
    return std::filesystem::read_symlink("/proc/self/exe", error).parent_path();
}

std::filesystem::path KPath::GetLogPath()
{
    return GetRootPath() / LOG_FILE_PATH;
}

std::filesystem::path KPath::GetConfigPath()
{
    return GetRootPath() / CONFIG_FILE_PATH;
}
} // namespace KDrone
