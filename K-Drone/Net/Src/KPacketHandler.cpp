#include "KPacketHandler.h"

#include "KDeserializer.h"
#include "KLogger.h"
#include "KProtocol.h"

namespace KDrone
{
static std::span<const std::uint8_t> ToBytes(const std::string_view data)
{
    const std::span<const std::uint8_t> bytes(reinterpret_cast<const std::uint8_t *>(data.data()), data.size());
    return bytes;
}

bool KPacketHandler::FindPacket(const std::string_view received, std::size_t &packetSize)
{
    packetSize = 0;
    if (received.size() < KPacketHeader::K_SERIALIZED_SIZE)
    {
        return true;
    }

    KPacketHeader header;
    KDeserializer deserializer(ToBytes(received));
    deserializer >> header;
    // 깨진 길이를 믿고 끝없이 기다리지 않게 막는다.
    constexpr std::size_t MAX_PAYLOAD_SIZE = KFrameHeader::K_MAX_PACKET_SIZE - KPacketHeader::K_SERIALIZED_SIZE;
    if (!deserializer.IsValid() || header.payloadSize > MAX_PAYLOAD_SIZE)
    {
        return false;
    }

    const std::size_t size = KPacketHeader::K_SERIALIZED_SIZE + header.payloadSize;
    if (received.size() >= size)
    {
        packetSize = size;
    }
    return true;
}

void KPacketHandler::ProcessPacket(const std::string_view packet, const std::string &sender)
{
    KPacketHeader header;
    KDeserializer deserializer(ToBytes(packet));
    deserializer >> header;
    if (!deserializer.IsValid() || header.payloadSize != packet.size() - KPacketHeader::K_SERIALIZED_SIZE)
    {
        KLOG_DEBUG("잘못된 패킷을 버립니다: %zu바이트 (%s)", packet.size(), sender.c_str());
        return;
    }

    if (GetDevice(header.messageId) != KDevice::PI5)
    {
        // TODO: 다른 장치로 가는 패킷 전달. 지금은 장치의 주소를 몰라 버린다.
        KLOG_DEBUG("Pi5로 온 패킷이 아니라 버립니다: 0x%04X (%s)", header.messageId, sender.c_str());
        return;
    }

    switch (RemoveDevice(header.messageId))
    {
    case K_NFY_HEART_BEAT:
        OnHeartBeat(sender);
        break;
    case K_NFY_SEND_FRAME:
        OnFrame(deserializer, sender);
        break;
    default:
        KLOG_DEBUG("모르는 메시지를 버립니다: 0x%04X (%s)", header.messageId, sender.c_str());
        break;
    }
}

void KPacketHandler::OnHeartBeat(const std::string &sender)
{
    // 살아 있다는 표시는 KNetworkManager가 데이터를 받을 때 KSessionManager에 남긴다.
    KLOG_DEBUG("하트비트를 받았습니다. (%s)", sender.c_str());
}

void KPacketHandler::OnFrame(KDeserializer &payload, const std::string &sender)
{
    KFrameHeader frame;
    payload >> frame;
    const std::span<const std::uint8_t> chunk = payload.ReadBytes(frame.chunkSize);
    if (!payload.IsValid() || chunk.empty() || frame.chunkIndex >= frame.chunkCount)
    {
        KLOG_DEBUG("잘못된 영상 조각을 버립니다. (%s)", sender.c_str());
        return;
    }

    // TODO: KFrameAssembler로 합쳐 보여주기. 지금은 영상을 받아 갈 곳이 없어 조각만 확인한다.
    KLOG_DEBUG("영상 %u번의 조각 %u/%u을 받았습니다. (%s)", static_cast<unsigned>(frame.frameId), frame.chunkIndex + 1U,
               static_cast<unsigned>(frame.chunkCount), sender.c_str());
}
} // namespace KDrone
