#include "KConsole.h"

#include "KCmd.h"
#include "KLogger.h"

namespace KDrone
{
// 입력이 없을 때 Update가 돌아오는 시간. 종료 요청에도 이 안에 반응한다.
constexpr std::chrono::milliseconds POLL_TIMEOUT{200};
constexpr std::size_t MAX_LINE_BYTES = 1024;

void KConsole::Update()
{
    // poll은 음수 fd를 무시하므로 입력이 끊긴 뒤에는 시간만 기다린다.
    pollfd input{inputFd, POLLIN, 0};
    const int ready = poll(&input, 1, static_cast<int>(POLL_TIMEOUT.count()));
    if (ready == 0 || (ready < 0 && errno == EINTR))
    {
        return;
    }

    std::array<char, 256> buffer;
    const ssize_t size = ready < 0 ? -1 : read(inputFd, buffer.data(), buffer.size());
    if (size < 0 && errno == EINTR)
    {
        return;
    }

    if (size == 0 && isatty(inputFd) == 1 && (input.revents & POLLHUP) == 0)
    {
        return;
    }

    if (size <= 0)
    {
        KLOG_INFO("키보드 입력이 없어 콘솔을 끕니다.");
        inputFd = -1;
        return;
    }

    OnInput(std::string_view(buffer.data(), static_cast<std::size_t>(size)));
}

void KConsole::OnInput(const std::string_view inInput)
{
    for (const char character : inInput)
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
} // namespace KDrone
