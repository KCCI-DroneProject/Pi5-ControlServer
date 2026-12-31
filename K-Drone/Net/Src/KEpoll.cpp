#include "KEpoll.h"

namespace KDrone
{
KEpoll::~KEpoll()
{
    if (epollFd >= 0)
    {
        close(epollFd);
    }
}

bool KEpoll::Add(const int socketFd) const
{
    // 읽지 않은 데이터가 남아 있으면 계속 알려주는 기본 방식(레벨 트리거)을 쓴다.
    epoll_event event{};
    event.events = EPOLLIN;
    event.data.fd = socketFd;

    const int result = epoll_ctl(epollFd, EPOLL_CTL_ADD, socketFd, &event);
    return result == 0;
}

bool KEpoll::Modify(const int socketFd, const std::uint32_t eventTypes) const
{
    epoll_event event{};
    event.events = eventTypes;
    event.data.fd = socketFd;

    const int result = epoll_ctl(epollFd, EPOLL_CTL_MOD, socketFd, &event);
    return result == 0;
}

int KEpoll::Wait(const std::span<epoll_event> outEvents, const std::chrono::milliseconds timeout) const
{
    const int maxEvents = static_cast<int>(outEvents.size());
    const int timeoutMs = static_cast<int>(timeout.count());
    const int count = epoll_wait(epollFd, outEvents.data(), maxEvents, timeoutMs);
    return count;
}
} // namespace KDrone
