#pragma once

namespace KDrone
{
// 드론이 보낸 패킷을 해석해 메시지 ID별 함수로 넘긴다. 소켓은 다루지 않는다.
class KPacketHandler final
{
public:
    KPacketHandler() = delete;

    // TCP용. inReceived 맨 앞에 있는 패킷의 크기를 구한다. 아직 다 오지 않았으면 outPacketSize가 0이다.
    // 패킷이 아닌 데이터면 false다. 다음 패킷의 시작을 찾을 수 없으므로 연결을 끊어야 한다.
    [[nodiscard]] static bool FindPacket(const std::string_view inReceived, std::size_t &outPacketSize);

    static void ProcessPacket(const std::string_view inPacket, const std::string &inSender);
};
} // namespace KDrone
