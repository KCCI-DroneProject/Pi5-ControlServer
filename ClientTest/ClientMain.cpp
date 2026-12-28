// 채팅 서버를 확인하는 테스트용 클라이언트. 사용법: ClientTest [서버 IPv4 주소]
#include "KDefine.h"
#include "KSession.h"

// 하트비트를 확인하는 주기.
constexpr std::chrono::milliseconds POLL_TIMEOUT{200};

int main(const int argumentCount, const char *const arguments[])
{
    const std::string address = argumentCount > 1 ? arguments[1] : "127.0.0.1";
    KDrone::KSocket socket = KDrone::KSocket::Connect(address, KDrone::SERVER_PORT);
    if (!socket.IsValid())
    {
        std::printf("%s에 접속하지 못했습니다: %s\n", address.c_str(), std::strerror(errno));
        return 1;
    }
    KDrone::KSession server(std::move(socket));
    std::printf("%s에 접속했습니다. 메시지를 입력하세요. (Ctrl+D로 나가기)\n", address.c_str());
    std::fflush(stdout);

    std::array<char, 1024> buffer;
    while (true)
    {
        std::array<pollfd, 2> inputs{{{STDIN_FILENO, POLLIN, 0}, {server.GetSocketFd(), POLLIN, 0}}};
        if (poll(inputs.data(), inputs.size(), static_cast<int>(POLL_TIMEOUT.count())) < 0)
        {
            return 1;
        }

        if (inputs[1].revents != 0)
        {
            std::vector<std::string> messages;
            const bool isConnected = server.Receive(messages);
            for (const std::string &message : messages)
            {
                std::printf("서버: %s\n", message.c_str());
            }
            std::fflush(stdout);
            if (!isConnected)
            {
                std::printf("서버와 연결이 끝났습니다.\n");
                return 0;
            }
        }
        if (!server.Update())
        {
            std::printf("서버의 응답이 없어 연결을 끊습니다.\n");
            return 1;
        }
        if (inputs[0].revents != 0)
        {
            const ssize_t size = read(STDIN_FILENO, buffer.data(), buffer.size());
            if (size <= 0)
            {
                return 0;
            }
            std::string_view message(buffer.data(), static_cast<std::size_t>(size));
            if (message.ends_with('\n'))
            {
                message.remove_suffix(1); // Send()가 줄바꿈을 붙인다.
            }
            if (!server.Send(message))
            {
                std::printf("메시지를 보내지 못했습니다.\n");
                return 1;
            }
        }
    }
}
