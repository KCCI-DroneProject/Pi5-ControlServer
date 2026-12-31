#include "KPacketHandler.h"

#include "KDeserializer.h"
#include "KLogger.h"
#include "KNetworkUtil.h"
#include "KProtocol.h"

namespace KDrone
{
static void OnHeartBeat([[maybe_unused]] KDeserializer &inOutPayload, const std::string &inSender)
{
    // 살아 있다는 표시는 KNetworkManager가 데이터를 받을 때 KSessionManager에 남긴다.
    KLOG_DEBUG("하트비트를 받았습니다. (%s)", inSender.c_str());
}

static void OnFrame(KDeserializer &inOutPayload, const std::string &inSender)
{
    KFrameHeader frame;
    inOutPayload >> frame;
    const std::span<const std::uint8_t> chunk = inOutPayload.ReadBytes(frame.chunkSize);
    if (!inOutPayload.IsValid() || chunk.empty() || frame.chunkIndex >= frame.chunkCount)
    {
        KLOG_DEBUG("잘못된 영상 조각을 버립니다. (%s)", inSender.c_str());
        return;
    }

    // TODO: KFrameAssembler로 합쳐 보여주기. 지금은 영상을 받아 갈 곳이 없어 조각만 확인한다.
    KLOG_DEBUG("영상 %u번의 조각 %u/%u을 받았습니다. (%s)", static_cast<unsigned>(frame.frameId), frame.chunkIndex + 1U,
               static_cast<unsigned>(frame.chunkCount), inSender.c_str());
}

using KHandler = void (*)(KDeserializer &inOutPayload, const std::string &inSender);

// 메시지를 추가하려면 함수를 만들고 여기에 연결한다.
static const std::unordered_map<std::uint16_t, KHandler> handlers{
    {K_NFY_HEART_BEAT, OnHeartBeat},
    {K_NFY_SEND_FRAME, OnFrame},
};

bool KPacketHandler::FindPacket(const std::string_view inReceived, std::size_t &outPacketSize)
{
    outPacketSize = 0;
    if (inReceived.size() < KPacketHeader::K_SERIALIZED_SIZE)
    {
        return true;
    }

    KPacketHeader header;
    KDeserializer deserializer(KNetworkUtil::ToBytes(inReceived));
    deserializer >> header;
    // 깨진 길이를 믿고 끝없이 기다리지 않게 막는다.
    constexpr std::size_t MAX_PAYLOAD_SIZE = KFrameHeader::K_MAX_PACKET_SIZE - KPacketHeader::K_SERIALIZED_SIZE;
    if (!deserializer.IsValid() || header.payloadSize > MAX_PAYLOAD_SIZE)
    {
        return false;
    }

    const std::size_t size = KPacketHeader::K_SERIALIZED_SIZE + header.payloadSize;
    if (inReceived.size() >= size)
    {
        outPacketSize = size;
    }
    return true;
}

void KPacketHandler::ProcessPacket(const std::string_view inPacket, const std::string &inSender)
{
    KPacketHeader header;
    KDeserializer deserializer(KNetworkUtil::ToBytes(inPacket));
    deserializer >> header;
    if (!deserializer.IsValid() || header.payloadSize != inPacket.size() - KPacketHeader::K_SERIALIZED_SIZE)
    {
        KLOG_DEBUG("잘못된 패킷을 버립니다: %zu바이트 (%s)", inPacket.size(), inSender.c_str());
        return;
    }

    if (GetDevice(header.messageId) != KDevice::PI5)
    {
        // TODO: 다른 장치로 가는 패킷 전달. 지금은 장치의 주소를 몰라 버린다.
        KLOG_DEBUG("Pi5로 온 패킷이 아니라 버립니다: 0x%04X (%s)", header.messageId, inSender.c_str());
        return;
    }

    const auto found = handlers.find(RemoveDevice(header.messageId));
    if (found == handlers.end())
    {
        KLOG_DEBUG("모르는 메시지를 버립니다: 0x%04X (%s)", header.messageId, inSender.c_str());
        return;
    }
    found->second(deserializer, inSender);
}
} // namespace KDrone
