#pragma once

namespace KDrone
{
/* Version */
constexpr const char *K_CONTROL_SERVER_VERSION = "0.2.0";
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

/* Path */
// 실행 파일이 있는 폴더 기준 상대 경로. 실제 경로는 KPath로 얻는다.
constexpr const char *K_LOG_FILE_PATH = "logs/KDrone.log";
constexpr const char *K_CONFIG_FILE_PATH = "config.yaml";
constexpr const char *K_WEB_PAGE_FILE_PATH = "Web/index.html";

/* Config */
// config.yaml의 맨 바깥 항목 이름.
constexpr const char *K_CONFIG_DRONE_KEY = "drone";
constexpr const char *K_CONFIG_WEB_KEY = "web";
constexpr const char *K_CONFIG_SESSION_KEY = "session";
constexpr const char *K_CONFIG_LOG_KEY = "log";

/* Log */
constexpr std::size_t K_LOG_MAX_FILE_BYTES = 5 * 1024 * 1024;

// 현재 파일 외에 보관하는 지난 파일 수. 현재 파일까지 모두 3개다.
constexpr std::size_t K_LOG_ROTATED_FILE_COUNT = 2;
constexpr std::size_t K_LOG_QUEUE_SIZE = 8192;
constexpr std::chrono::seconds K_LOG_FLUSH_PERIOD{1};
} // namespace KDrone
