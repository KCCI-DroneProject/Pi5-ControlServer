#pragma once

#include "KConfigType.h"
#include "KEpoll.h"
#include "KSocket.h"

namespace KDrone
{
// 서버의 공통 뼈대. 설정대로 소켓을 열어 자기 스레드에서 epoll로 기다리고, 할 일은 자식 클래스가 정한다.
class KServerBase
{
public:
    KServerBase() = default;
    virtual ~KServerBase() = default;
    KServerBase(const KServerBase &) = delete;
    KServerBase &operator=(const KServerBase &) = delete;
    KServerBase(KServerBase &&) = delete;
    KServerBase &operator=(KServerBase &&) = delete;

    // 결과와 실패한 원인은 로그로 남긴다.
    [[nodiscard]] bool Open();
    void Close();
    // 새 설정으로 다시 연다. 실패하면 이전 설정으로 되돌리고 false다.
    [[nodiscard]] bool SetConfig(const KServerConfig &newConfig);

    [[nodiscard]] bool IsOpen() const { return serverSocket.IsValid(); }
    [[nodiscard]] const KServerConfig &GetConfig() const { return config; }

protected:
    virtual void OnOpen() {}
    virtual void OnClose() {}

    virtual void OnSocketReady(const int socketFd) = 0;
    virtual void Update() {}

    // TCP용. 접속 하나를 받아 epoll에 등록한다. 받지 못했으면 빈 소켓이다.
    [[nodiscard]] KSocket AcceptClient();

    KEpoll epoll;
    KSocket serverSocket;
    KServerConfig config;

private:
    // 실패하면 빈 소켓을 돌려주고 원인은 errno에 남는다.
    [[nodiscard]] KSocket OpenSocket() const;
    [[nodiscard]] KSocket OpenUDP() const;
    [[nodiscard]] KSocket OpenTCP() const;

    void Run(const std::stop_token stopToken);

    std::jthread thread;
};
} // namespace KDrone
