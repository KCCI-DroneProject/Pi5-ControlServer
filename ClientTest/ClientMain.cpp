// 입력한 줄을 서버에 보내는 테스트용 클라이언트. 사용법: ClientTest [서버 IPv4 주소] [udp|tcp]
#include "KSocket.h"

// config.yaml의 drone.port와 같아야 한다.
constexpr std::uint16_t SERVER_PORT = 9000;

int main(const int argumentCount, const char *const arguments[])
{
    const std::string address = argumentCount > 1 ? arguments[1] : "127.0.0.1";
    const std::string_view protocol = argumentCount > 2 ? arguments[2] : "udp";
    if (protocol != "udp" && protocol != "tcp")
    {
        std::printf("사용법: ClientTest [서버 IPv4 주소] [udp|tcp]\n");
        return 1;
    }

    const int type = protocol == "tcp" ? SOCK_STREAM : SOCK_DGRAM;
    const KDrone::KSocket socket = KDrone::KSocket::Connect(address, SERVER_PORT, type);
    if (!socket.IsValid())
    {
        std::printf("%s로 보낼 준비를 하지 못했습니다: %s\n", address.c_str(), std::strerror(errno));
        return 1;
    }
    std::printf("%s로 보낼 메시지를 입력하세요. (Ctrl+D로 나가기)\n", address.c_str());
    std::fflush(stdout);

    std::array<char, 1024> buffer;
    while (true)
    {
        const ssize_t size = read(STDIN_FILENO, buffer.data(), buffer.size());
        if (size <= 0)
        {
            return 0;
        }

        const std::string_view message(buffer.data(), static_cast<std::size_t>(size));
        if (socket.Send(message) < 0)
        {
            std::printf("메시지를 보내지 못했습니다: %s\n", std::strerror(errno));
            return 1;
        }
    }
}
