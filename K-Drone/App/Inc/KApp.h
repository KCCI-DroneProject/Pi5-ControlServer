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

    inline static bool initialized = false;
    std::atomic<bool> stopRequested = false;
};
} // namespace KDrone
