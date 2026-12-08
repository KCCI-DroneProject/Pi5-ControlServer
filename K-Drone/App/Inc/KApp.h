#pragma once

#include <atomic>

namespace KDrone
{
class KApp final
{
public:
    KApp() = default;
    ~KApp();
    KApp(const KApp&) = delete;
    KApp& operator=(const KApp&) = delete;

    [[nodiscard]] bool Init();
    void Deinit();
    void Run();
    void Stop();

private:
    void Update();

    // 빌드 테스트
    inline static bool initialized = false;
    std::atomic<bool> running = false;
};
} // namespace KDrone
