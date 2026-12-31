#pragma once

namespace KDrone
{
// 여러 소켓을 등록해 두고 데이터가 온 소켓만 알려준다. 등록한 소켓은 닫히면 자동으로 빠진다.
class KEpoll final
{
public:
    KEpoll() : epollFd(epoll_create1(EPOLL_CLOEXEC)) {}
    ~KEpoll();
    KEpoll(const KEpoll &) = delete;
    KEpoll &operator=(const KEpoll &) = delete;
    KEpoll(KEpoll &&) = delete;
    KEpoll &operator=(KEpoll &&) = delete;

    [[nodiscard]] bool Add(const int socketFd) const;
    [[nodiscard]] bool Modify(const int socketFd, const std::uint32_t eventTypes) const;
    [[nodiscard]] int Wait(const std::span<epoll_event> outEvents, const std::chrono::milliseconds timeout) const;

private:
    int epollFd;
};
} // namespace KDrone
