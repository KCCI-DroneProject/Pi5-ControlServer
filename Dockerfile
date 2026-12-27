FROM debian:trixie-slim AS build

RUN apt-get update \
    && apt-get install -y --no-install-recommends cmake g++ libspdlog-dev ninja-build \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /src
COPY CMakeLists.txt .
COPY K-Drone/ K-Drone/
RUN cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release \
    && cmake --build build

# 실행 이미지에는 컴파일러 없이 실행 파일과 필요한 라이브러리만 넣는다.
FROM debian:trixie-slim

RUN apt-get update \
    && apt-get install -y --no-install-recommends libspdlog1.15 tzdata \
    && rm -rf /var/lib/apt/lists/*

# 로그는 실행 파일 옆 /app/logs에 남는다. (KPath)
WORKDIR /app
COPY --from=build /src/build/Pi5-ControlServer .

# root가 아닌 사용자로 실행한다. (compose에서는 logs/ 소유자로 바꾼다)
USER nobody

# exec 형식: 서버가 PID 1이 되어 docker stop의 SIGTERM을 직접 받고 정상 종료한다.
CMD ["./Pi5-ControlServer"]
