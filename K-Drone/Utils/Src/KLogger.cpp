#include "KLogger.h"

#include "KDefine.h"

#include <spdlog/async.h>
#include <spdlog/sinks/rotating_file_sink.h>
#include <spdlog/sinks/stdout_color_sinks.h>

#include <memory>
#include <string>
#include <vector>

namespace KDrone
{
KLogger::KLogger()
{
    std::vector<spdlog::sink_ptr> sinks{std::make_shared<spdlog::sinks::stdout_color_sink_mt>()};
    std::string fileError;
    try
    {
        sinks.push_back(std::make_shared<spdlog::sinks::rotating_file_sink_mt>(LOG_FILE_PATH, LOG_MAX_FILE_BYTES,
                                                                               LOG_ROTATED_FILE_COUNT));
    }
    catch (const spdlog::spdlog_ex &error)
    {
        // 로그 파일 때문에 서버가 멈추지 않게 콘솔 로그만으로 계속한다.
        fileError = error.what();
    }

    spdlog::init_thread_pool(LOG_QUEUE_SIZE, 1);
    // 큐가 가득 차도 제어 루프가 기다리지 않게 오래된 로그를 버린다.
    const std::shared_ptr<spdlog::logger> logger = std::make_shared<spdlog::async_logger>(
        "KDrone", sinks.begin(), sinks.end(), spdlog::thread_pool(), spdlog::async_overflow_policy::overrun_oldest);
    logger->set_level(K_DEBUG ? spdlog::level::debug : spdlog::level::info);
    logger->set_pattern("%Y-%m-%d %H:%M:%S.%e [%^%l%$] %s:%# %!(): %v");
    logger->flush_on(spdlog::level::warn);
    spdlog::set_default_logger(logger);
    spdlog::flush_every(LOG_FLUSH_PERIOD);

    if (!fileError.empty())
    {
        KLOG_WARN("로그 파일을 열지 못해 콘솔에만 남깁니다: {}", fileError);
    }
}

KLogger::~KLogger()
{
    // 큐에 남은 로그를 모두 쓰고 로그 스레드를 끝낸다.
    spdlog::shutdown();
}
} // namespace KDrone
