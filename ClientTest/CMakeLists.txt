# 서버와 같은 KSession을 쓰는 테스트용 클라이언트. 서버 실행 파일에는 들어가지 않는다.
add_executable(ClientTest
    ClientMain.cpp
    ${PROJECT_SOURCE_DIR}/K-Drone/Net/Src/KSession.cpp
    ${PROJECT_SOURCE_DIR}/K-Drone/Net/Src/KSocket.cpp
    ${PROJECT_SOURCE_DIR}/K-Drone/Utils/Src/KNetworkUtil.cpp
)

target_include_directories(ClientTest PRIVATE
    ${PROJECT_SOURCE_DIR}/K-Drone/Net/Inc
    ${PROJECT_SOURCE_DIR}/K-Drone/System/Inc
    ${PROJECT_SOURCE_DIR}/K-Drone/Utils/Inc
)

# 서버의 PCH를 같이 쓰려면 컴파일 옵션과 라이브러리가 서버와 같아야 한다.
target_compile_options(ClientTest PRIVATE $<TARGET_PROPERTY:${PROJECT_NAME},COMPILE_OPTIONS>)
target_link_libraries(ClientTest PRIVATE Threads::Threads spdlog::spdlog yaml-cpp::yaml-cpp)
target_precompile_headers(ClientTest REUSE_FROM ${PROJECT_NAME})
