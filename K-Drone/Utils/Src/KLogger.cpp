#include "KLogger.h"

#include "KDefine.h"
#include "KPath.h"

#include <spdlog/async.h>
#include <spdlog/sinks/rotating_file_sink.h>
#include <spdlog/sinks/stdout_color_sinks.h>
#include <spdlog/spdlog.h>

namespace KDrone
{
// 쓰는 쪽은 KLOG_* 매크로만 알면 되고 로거가 두 개 생기면 안 되므로, 헤더에 드러내지 않고 이 파일 안에만 둔다.
class KLogger final
{
public:
    KLogger();
    ~KLogger();
    KLogger(const KLogger &) = delete;
    KLogger &operator=(const KLogger &) = delete;
    KLogger(KLogger &&) = delete;
    KLogger &operator=(KLogger &&) = delete;
};

KLogger::KLogger()
{
    std::vector<spdlog::sink_ptr> sinks{std::make_shared<spdlog::sinks::stdout_color_sink_mt>()};
    std::string fileError;
    try
    {
        sinks.push_back(std::make_shared<spdlog::sinks::rotating_file_sink_mt>(
            KPath::GetLogPath().string(), K_LOG_MAX_FILE_BYTES, K_LOG_ROTATED_FILE_COUNT));
    }
    catch (const spdlog::spdlog_ex &error)
    {
        // 로그 파일 때문에 서버가 멈추지 않게 콘솔 로그만으로 계속한다.
        fileError = error.what();
    }

    spdlog::init_thread_pool(K_LOG_QUEUE_SIZE, 1);
    // 큐가 가득 차도 제어 루프가 기다리지 않게 오래된 로그를 버린다.
    const std::shared_ptr<spdlog::logger> logger = std::make_shared<spdlog::async_logger>(
        "KDrone", sinks.begin(), sinks.end(), spdlog::thread_pool(), spdlog::async_overflow_policy::overrun_oldest);
    // config.yaml을 읽기 전까지 쓰는 레벨. 읽은 뒤에는 SetLogLevel로 바뀐다.
    logger->set_level(K_DEBUG ? spdlog::level::debug : spdlog::level::info);
    logger->set_pattern("%Y-%m-%d %H:%M:%S.%e [%^%l%$] %s:%# %!(): %v");
    logger->flush_on(spdlog::level::warn);
    spdlog::set_default_logger(logger);
    spdlog::flush_every(K_LOG_FLUSH_PERIOD);

    if (!fileError.empty())
    {
        KLOG_WARN("로그 파일을 열지 못해 콘솔에만 남깁니다: %s", fileError.c_str());
    }
}

KLogger::~KLogger()
{
    spdlog::shutdown();
}

// main 전에 만들어지고 main이 끝난 뒤 정리된다. 정리된 뒤에 다른 전역 객체의 소멸자가 남기는 로그는 버려진다.
const KLogger logger;

void WriteLog(const spdlog::level::level_enum level, const char *inFile, const int line, const char *inFunction, const char *inFormat, ...)
{
    spdlog::logger *const target = spdlog::default_logger_raw();
    // 꺼진 레벨은 문자열을 만들지 않고 바로 끝낸다.
    if (target == nullptr || !target->should_log(level))
    {
        return;
    }

    std::va_list args;
    va_start(args, inFormat);
    std::va_list lengthArgs;
    va_copy(lengthArgs, args);
    const int length = std::vsnprintf(nullptr, 0, inFormat, lengthArgs);
    va_end(lengthArgs);

    std::string message;
    if (length >= 0)
    {
        message.resize(static_cast<std::size_t>(length));
        std::vsnprintf(message.data(), message.size() + 1, inFormat, args);
    }
    else
    {
        // 서식을 처리하지 못해도 로그 자체는 잃지 않게 원문을 남긴다.
        message = inFormat;
    }
    va_end(args);

    target->log(spdlog::source_loc{inFile, line, inFunction}, level, spdlog::string_view_t(message));
}

void SetLogLevel(const spdlog::level::level_enum level)
{
    spdlog::set_level(level);
}
} // namespace KDrone
