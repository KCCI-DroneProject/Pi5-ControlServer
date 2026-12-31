#include "KCmd.h"

namespace KDrone
{
constexpr std::string_view BLANKS = " \t\r";

static bool IsSameName(const std::string_view inLeft, const std::string_view inRight)
{
    const auto toLower = [](const unsigned char character) { return std::tolower(character); };
    const bool isSame = std::ranges::equal(inLeft, inRight, {}, toLower, toLower);
    return isSame;
}

KCmdItem::KCmdItem(const char *_group, const char *_name, const char *_usage, const char *_desc, const KHandler _handler)
    : group(_group), name(_name), usage(_usage), desc(_desc), handler(_handler)
{
    KCmd::Register(*this);
}

KCmdItem::KCmdItem(const char *_group, const char *_desc) : KCmdItem(_group, "<command>", "", _desc, nullptr)
{
}

void KCmd::Register(KCmdItem &inOutItem)
{
    if (first == nullptr)
    {
        first = &inOutItem;
    }
    else
    {
        tail->next = &inOutItem;
    }
    tail = &inOutItem;
}

std::string KCmd::Execute(std::string_view inLine)
{
    std::scoped_lock lock(mutex);
    output.clear();

    const std::string_view group = NextWord(inLine);
    if (group.empty())
    {
        return "";
    }

    const std::string_view name = NextWord(inLine);
    bool isKnownGroup = false;
    for (const KCmdItem *item = first; item != nullptr; item = item->next)
    {
        if (!IsSameName(group, item->group))
        {
            continue;
        }
        isKnownGroup = true;
        if (item->handler != nullptr && IsSameName(name, item->name))
        {
            if (!item->handler(inLine))
            {
                PrintItem("usage: ", *item);
            }
            return output;
        }
    }

    // 없는 명령이면 그 그룹의 명령을, 없는 그룹이면 그룹 목록을 보여준다.
    if (!isKnownGroup)
    {
        Printf("commands:\n");
    }
    for (const KCmdItem *item = first; item != nullptr; item = item->next)
    {
        const bool isGroupItem = item->handler == nullptr;
        if (isKnownGroup ? !isGroupItem && IsSameName(group, item->group) : isGroupItem)
        {
            PrintItem("  ", *item);
        }
    }
    return output;
}

void KCmd::Printf(const char *inFormat, ...)
{
    std::va_list args;
    va_start(args, inFormat);
    std::va_list lengthArgs;
    va_copy(lengthArgs, args);
    const int length = std::vsnprintf(nullptr, 0, inFormat, lengthArgs);
    va_end(lengthArgs);

    if (length > 0)
    {
        const std::size_t offset = output.size();
        output.resize(offset + static_cast<std::size_t>(length));
        std::vsnprintf(output.data() + offset, static_cast<std::size_t>(length) + 1, inFormat, args);
    }
    va_end(args);
}

std::string_view KCmd::NextWord(std::string_view &inOutArgs)
{
    const auto skipBlanks = [&inOutArgs]
    { inOutArgs.remove_prefix(std::min(inOutArgs.find_first_not_of(BLANKS), inOutArgs.size())); };

    skipBlanks();
    const std::string_view word = inOutArgs.substr(0, inOutArgs.find_first_of(BLANKS));
    inOutArgs.remove_prefix(word.size());
    skipBlanks();
    return word;
}

void KCmd::PrintItem(const char *inPrefix, const KCmdItem &inItem)
{
    const char *const separator = inItem.usage[0] == '\0' ? "" : " ";
    Printf("%s%s %s%s%s - %s\n", inPrefix, inItem.group, inItem.name, separator, inItem.usage, inItem.desc);
}
} // namespace KDrone
