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

    KConsole console;
};
} // namespace KDrone
