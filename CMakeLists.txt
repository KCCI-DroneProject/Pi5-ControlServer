cmake_minimum_required(VERSION 3.25)

project(Pi5-ControlServer LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Debug CACHE STRING "Build type" FORCE)
endif()

# 직접 작성하는 소스 폴더. 폴더 안의 .cpp는 자동 포함되므로 새 폴더를 만들 때만 추가한다.
set(KDRONE_SOURCES
    K-Drone/*.cpp
    K-Drone/App/Src/*.cpp
    K-Drone/Commands/Src/*.cpp
    K-Drone/Managers/Src/*.cpp
    K-Drone/Net/Src/*.cpp
    K-Drone/Utils/Src/*.cpp
)

# 헤더 폴더.
set(KDRONE_INCLUDE_DIRS
    K-Drone/App/Inc
    K-Drone/Managers/Inc
    K-Drone/Net/Inc
    K-Drone/System/Inc
    K-Drone/Utils/Inc
)

file(GLOB KDRONE_SOURCE_FILES CONFIGURE_DEPENDS ${KDRONE_SOURCES})

find_package(Threads REQUIRED)
# sudo apt install libspdlog-dev
find_package(spdlog REQUIRED)
# sudo apt install libyaml-cpp-dev
find_package(yaml-cpp REQUIRED)

# 장치들이 함께 쓰는 통신 프로토콜. (Git 서브모듈)
if(NOT EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/External/Common-NetworkLib/CMakeLists.txt")
    message(FATAL_ERROR "서브모듈이 없습니다. 'git submodule update --init'을 실행하세요.")
endif()
add_subdirectory(External/Common-NetworkLib)

add_executable(${PROJECT_NAME} ${KDRONE_SOURCE_FILES})

target_include_directories(${PROJECT_NAME} PRIVATE ${KDRONE_INCLUDE_DIRS})

target_compile_options(${PROJECT_NAME} PRIVATE -Wall -Wextra -Wpedantic)

# Release는 Pi5(Cortex-A76) 전용으로 최적화한다. 이 빌드는 다른 CPU에서 실행되지 않을 수 있다.
target_compile_options(${PROJECT_NAME} PRIVATE $<$<CONFIG:Release>:-mcpu=cortex-a76>)

target_link_libraries(${PROJECT_NAME} PRIVATE KNetwork Threads::Threads spdlog::spdlog yaml-cpp::yaml-cpp)

# 서버는 실행 파일 옆의 config.yaml과 Web/을 읽는다. 원본을 고치면 다음 빌드 때 다시 복사된다.
configure_file(config.yaml config.yaml COPYONLY)
configure_file(Web/index.html Web/index.html COPYONLY)

# 미리 컴파일할 표준·시스템 헤더(PCH). 소스와 헤더에는 따로 include하지 않는다. 프로젝트 헤더는 넣지 않는다.
target_precompile_headers(${PROJECT_NAME} PRIVATE
    <algorithm>
    <arpa/inet.h>
    <array>
    <atomic>
    <cctype>
    <cerrno>
    <charconv>
    <chrono>
    <concepts>
    <csignal>
    <cstdarg>
    <cstddef>
    <cstdint>
    <cstdio>
    <cstring>
    <filesystem>
    <format>
    <fstream>
    <memory>
    <mutex>
    <netinet/in.h>
    <netinet/tcp.h>
    <poll.h>
    <span>
    <sstream>
    <stop_token>
    <string>
    <string_view>
    <sys/epoll.h>
    <sys/socket.h>
    <thread>
    <unistd.h>
    <unordered_map>
    <utility>
    <vector>
)

add_subdirectory(ClientTest)
