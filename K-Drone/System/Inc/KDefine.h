#pragma once

namespace KDrone
{
/* Version */
constexpr const char *K_CONTROL_SERVER_VERSION = "0.1.0";
constexpr const char *K_BANNER = R"(
----------------------------------------------------------------------------
 ___  __              ________  ________  ________  ________   _______
|\  \|\  \           |\   ___ \|\   __  \|\   __  \|\   ___  \|\  ___ \
\ \  \/  /|_  _______\ \  \_|\ \ \  \|\  \ \  \|\  \ \  \\ \  \ \   __/|
 \ \   ___  \|\_______\ \  \ \\ \ \   _  _\ \  \\\  \ \  \\ \  \ \  \_|/__
  \ \  \\ \  \|_______|\ \  \_\\ \ \  \\  \\ \  \\\  \ \  \\ \  \ \  \_|\ \
   \ \__\\ \__\         \ \_______\ \__\\ _\\ \_______\ \__\\ \__\ \_______\
    \|__| \|__|          \|_______|\|__|\|__|\|_______|\|__| \|__|\|_______|
----------------------------------------------------------------------------)";

/* System */
// Release 빌드에서는 CMake가 NDEBUG를 정의한다.
#ifdef NDEBUG
constexpr bool K_DEBUG = false;
#else
constexpr bool K_DEBUG = true;
#endif

/* Net */
// config.yaml에 값이 없을 때 쓰는 서버 설정의 기본값.
constexpr const char *K_SERVER_ADDRESS = "0.0.0.0";
constexpr std::uint16_t K_SERVER_PORT = 9000;
constexpr std::uint16_t K_WEB_PORT = 8083;

/* Path */
// 실행 파일이 있는 폴더 기준 상대 경로. 실제 경로는 KPath로 얻는다.
constexpr const char *K_LOG_FILE_PATH = "logs/KDrone.log";
constexpr const char *K_CONFIG_FILE_PATH = "config.yaml";
constexpr const char *K_WEB_PAGE_FILE_PATH = "Web/index.html";

/* Log */
constexpr std::size_t K_LOG_MAX_FILE_BYTES = 5 * 1024 * 1024;

// 현재 파일 외에 보관하는 지난 파일 수. 현재 파일까지 모두 3개다.
constexpr std::size_t K_LOG_ROTATED_FILE_COUNT = 2;
constexpr std::size_t K_LOG_QUEUE_SIZE = 8192;
constexpr std::chrono::seconds K_LOG_FLUSH_PERIOD{1};
} // namespace KDrone
