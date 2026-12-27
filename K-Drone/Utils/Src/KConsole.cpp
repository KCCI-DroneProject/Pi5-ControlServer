#include "KConsole.h"

#include "KCmd.h"
#include "KLogger.h"

namespace KDrone
{
namespace
{
// 종료 요청을 확인하는 주기.
constexpr std::chrono::milliseconds POLL_TIMEOUT{200};
constexpr std::size_t MAX_LINE_BYTES = 1024;
} // namespace

void KConsole::Start()
{
    thread = std::jthread([this](const std::stop_token stopToken) { Run(stopToken); });
}

void KConsole::Stop()
{
    thread = std::jthread();
}

void KConsole::Run(const std::stop_token stopToken)
{
    const bool isTerminal = isatty(STDIN_FILENO) == 1;
    std::array<char, 256> buffer;
    std::string line;
    bool isTooLong = false;

    while (!stopToken.stop_requested())
    {
        pollfd input{STDIN_FILENO, POLLIN, 0};
        const int ready = poll(&input, 1, static_cast<int>(POLL_TIMEOUT.count()));
        if (ready == 0 || (ready < 0 && errno == EINTR))
        {
            continue;
        }

        const ssize_t size = ready < 0 ? -1 : read(STDIN_FILENO, buffer.data(), buffer.size());
        if (size < 0 && errno == EINTR)
        {
            continue;
        }
        // 터미널에서 Ctrl+D를 눌러도 콘솔이 꺼지지 않게 한다.
        if (size == 0 && isTerminal && (input.revents & POLLHUP) == 0)
        {
            continue;
        }
        if (size <= 0)
        {
            // Docker나 systemd처럼 키보드가 없는 환경에서는 콘솔만 끄고 서버는 계속 돈다.
            KLOG_INFO("키보드 입력이 없어 콘솔을 끕니다.");
            return;
        }

        for (const char character : std::string_view(buffer.data(), static_cast<std::size_t>(size)))
        {
            if (character != '\n')
            {
                isTooLong = isTooLong || line.size() >= MAX_LINE_BYTES;
                if (!isTooLong)
                {
                    line += character;
                }
                continue;
            }

            if (isTooLong)
            {
                KLOG_WARN("명령이 너무 길어 무시합니다. (최대 %zu바이트)", MAX_LINE_BYTES);
            }
            else
            {
                std::printf("%s> ", KCmd::Execute(line).c_str());
                std::fflush(stdout);
            }
            line.clear();
            isTooLong = false;
        }
    }
}
} // namespace KDrone
