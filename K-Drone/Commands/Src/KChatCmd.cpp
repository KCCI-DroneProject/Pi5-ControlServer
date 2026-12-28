#include "KCmd.h"
#include "KNetworkManager.h"

namespace KDrone
{
static KCmdItem chatGroup("chat", "클라이언트와 1:1 채팅");

K_RELEASE_COMMAND(chat, send, "<message>", "클라이언트에게 메시지 보내기")
{
    if (args.empty())
    {
        return false;
    }
    if (!KNetworkManager::GetInstance().GetChatServer().Send(args))
    {
        KCmd::Printf("보내지 못했습니다. 연결된 클라이언트가 있는지 확인하세요.\n");
    }
    return true;
}

K_RELEASE_COMMAND(chat, status, "", "연결된 클라이언트 보기")
{
    const std::string address = KNetworkManager::GetInstance().GetChatServer().GetClientAddress();
    KCmd::Printf("클라이언트: %s\n", address.empty() ? "없음" : address.c_str());
    return true;
}
} // namespace KDrone
