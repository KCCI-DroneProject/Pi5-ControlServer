#pragma once

namespace KDrone
{
// 키보드로 입력한 줄을 KCmd에 넘기고 답을 화면에 출력한다.
class KConsole final
{
public:
    KConsole() = default;
    KConsole(const KConsole &) = delete;
    KConsole &operator=(const KConsole &) = delete;
    KConsole(KConsole &&) = delete;
    KConsole &operator=(KConsole &&) = delete;

    void Start();
    void Stop();

private:
    void Run(const std::stop_token stopToken);

    std::jthread thread;
};
} // namespace KDrone
