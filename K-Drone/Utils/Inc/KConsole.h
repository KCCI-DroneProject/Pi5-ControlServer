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

    // 입력을 잠깐 기다렸다가 들어온 만큼 처리한다. 입력이 끊긴 뒤에는 기다리기만 한다.
    void Update();

private:
    void OnInput(const std::string_view inInput);

    int inputFd = STDIN_FILENO;
    std::string line;
    bool isTooLong = false;
};
} // namespace KDrone
