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

    // 실패하면 원인은 errno에 남는다.
    [[nodiscard]] bool Add(const int socketFd) const;
    // events에 채운 개수. 시간이 지나면 0, 오류면 음수다. 소켓 번호는 data.fd에 있다.
    [[nodiscard]] int Wait(const std::span<epoll_event> events, const std::chrono::milliseconds timeout) const;

private:
    int epollFd;
};
} // namespace KDrone
