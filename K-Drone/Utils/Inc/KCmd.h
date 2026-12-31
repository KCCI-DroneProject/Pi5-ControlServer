#pragma once

namespace KDrone
{
struct KCmdItem final
{
    using KHandler = bool (*)(std::string_view args);

    KCmdItem(const char *_group, const char *_name, const char *_usage, const char *_desc, const KHandler _handler);
    KCmdItem(const char *_group, const char *_desc);
    KCmdItem(const KCmdItem &) = delete;
    KCmdItem &operator=(const KCmdItem &) = delete;
    KCmdItem(KCmdItem &&) = delete;
    KCmdItem &operator=(KCmdItem &&) = delete;

    const char *group;
    const char *name;
    const char *usage; // 인자 형식, 인자가 없으면 ""
    const char *desc;
    KHandler handler;         // 그룹 소개면 nullptr
    KCmdItem *next = nullptr; // 다음 명령, 마지막이면 nullptr
};

class KCmd final
{
public:
    KCmd() = delete;

    static void Register(KCmdItem &inOutItem);

    // 콘솔과 대시보드가 서로 다른 스레드에서 부르므로 한 번에 하나씩 실행한다.
    [[nodiscard]] static std::string Execute(std::string_view inLine);

    // 명령 본문에서 답을 쓴다. 여러 번 부르면 이어 붙는다.
    [[gnu::format(printf, 1, 2)]] static void Printf(const char *inFormat, ...);
    // inOutArgs에서 단어 하나를 떼어낸다. 남은 단어가 없으면 빈 문자열
    [[nodiscard]] static std::string_view NextWord(std::string_view &inOutArgs);

private:
    static void PrintItem(const char *inPrefix, const KCmdItem &inItem);

    static inline KCmdItem *first = nullptr;
    static inline KCmdItem *tail = nullptr;
    static inline std::mutex mutex;
    static inline std::string output; // mutex를 잡고 쓴다.
};
} // namespace KDrone

// 명령을 정의하면서 등록까지 한다. 바로 뒤에 { 본문 }을 쓴다. 입력 형식은 "<Group> <Name> <Usage>"다.
// 본문의 args는 명령 이름 뒤의 나머지 문자열이다. 인자가 잘못되면 false를 반환한다. 그러면 사용법이 출력된다.
// Debug와 Release 빌드 모두에 들어간다.
#define K_RELEASE_COMMAND(Group, Name, Usage, Desc)                                                                    \
    static bool Cmd_##Group##_##Name(std::string_view args);                                                           \
    static KDrone::KCmdItem Item_##Group##_##Name(#Group, #Name, Usage, Desc, Cmd_##Group##_##Name);                   \
    static bool Cmd_##Group##_##Name([[maybe_unused]] std::string_view args)

// Debug 빌드에만 들어간다. Release에서는 등록하지 않으므로 컴파일러가 쓰이지 않는 본문을 지운다.
#ifdef NDEBUG
#define K_COMMAND(Group, Name, Usage, Desc)                                                                            \
    [[maybe_unused]] static bool Cmd_##Group##_##Name([[maybe_unused]] std::string_view args)
#else
#define K_COMMAND K_RELEASE_COMMAND
#endif
