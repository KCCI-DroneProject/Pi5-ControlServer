#pragma once

namespace KDrone
{
class KDeserializer;

// 드론이 보낸 패킷을 해석해 메시지 ID별 함수로 넘긴다. 소켓은 다루지 않는다.
class KPacketHandler final
{
public:
    KPacketHandler() = delete;

    // TCP용. inReceived 맨 앞에 있는 패킷의 크기를 구한다. 아직 다 오지 않았으면 outPacketSize가 0이다.
    // 패킷이 아닌 데이터면 false다. 다음 패킷의 시작을 찾을 수 없으므로 연결을 끊어야 한다.
    [[nodiscard]] static bool FindPacket(const std::string_view inReceived, std::size_t &outPacketSize);

    // 패킷 하나를 처리한다. 형식이 틀리거나 모르는 메시지면 DEBUG 로그만 남기고 버린다.
    static void ProcessPacket(const std::string_view inPacket, const std::string &inSender);

private:
    static void OnHeartBeat(const std::string &inSender);
    static void OnFrame(KDeserializer &inOutPayload, const std::string &inSender);
};
} // namespace KDrone
