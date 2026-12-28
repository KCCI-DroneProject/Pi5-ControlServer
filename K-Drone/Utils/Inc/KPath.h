#pragma once

namespace KDrone
{
// 어디서 실행하든 실행 파일이 있는 폴더를 루트로 삼는다. 빌드 폴더, 옮긴 폴더, Docker에서 똑같이 동작한다.
class KPath final
{
public:
    KPath() = delete;

    [[nodiscard]] static std::filesystem::path GetRootPath();
    [[nodiscard]] static std::filesystem::path GetLogPath();
    [[nodiscard]] static std::filesystem::path GetConfigPath();
    [[nodiscard]] static std::filesystem::path GetWebPagePath();
};
} // namespace KDrone
