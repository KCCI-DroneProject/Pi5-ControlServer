#pragma once

#include "KConsole.h"

namespace KDrone
{
class KApp final
{
public:
    KApp() = default;
    ~KApp();
    KApp(const KApp&) = delete;
    KApp& operator=(const KApp&) = delete;
    KApp(KApp&&) = delete;
    KApp& operator=(KApp&&) = delete;

    void Deinit();
    [[nodiscard]] bool Init();
    [[nodiscard]] bool Run();

    static void Stop();

private:
    void Update();

    inline static bool initialized = false;
    inline static std::atomic<bool> stopRequested = false;
    static_assert(std::atomic<bool>::is_always_lock_free); // 신호 처리 함수에서 쓰기 위한 조건

    KConsole console;
};
} // namespace KDrone
