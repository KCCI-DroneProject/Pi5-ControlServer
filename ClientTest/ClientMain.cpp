// 채팅 서버를 확인하는 테스트용 클라이언트. 사용법: ClientTest [서버 IPv4 주소]
#include "KDefine.h"
#include "KSocket.h"

int main(const int argumentCount, const char *const arguments[])
{
    const std::string address = argumentCount > 1 ? arguments[1] : "127.0.0.1";
    const KDrone::KSocket server = KDrone::KSocket::Connect(address, KDrone::CHAT_PORT);
    if (!server.IsValid())
    {
        std::printf("%s에 접속하지 못했습니다: %s\n", address.c_str(), std::strerror(errno));
        return 1;
    }
    std::printf("%s에 접속했습니다. 메시지를 입력하세요. (Ctrl+D로 나가기)\n", address.c_str());
    std::fflush(stdout);

    std::array<char, 1024> buffer;
    while (true)
    {
        std::array<pollfd, 2> inputs{{{STDIN_FILENO, POLLIN, 0}, {server.GetDescriptor(), POLLIN, 0}}};
        if (poll(inputs.data(), inputs.size(), -1) < 0)
        {
            return 1;
        }

        if (inputs[1].revents != 0)
        {
            const ssize_t size = server.Receive(buffer);
            if (size <= 0)
            {
                std::printf("서버와 연결이 끝났습니다.\n");
                return 0;
            }
            std::printf("서버: %.*s", static_cast<int>(size), buffer.data());
            std::fflush(stdout);
        }
        if (inputs[0].revents != 0)
        {
            const ssize_t size = read(STDIN_FILENO, buffer.data(), buffer.size());
            if (size <= 0)
            {
                return 0;
            }
            if (!server.Send(std::string_view(buffer.data(), static_cast<std::size_t>(size))))
            {
                std::printf("메시지를 보내지 못했습니다.\n");
                return 1;
            }
        }
    }
}
