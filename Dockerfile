FROM debian:trixie-slim AS build

RUN apt-get update \
    && apt-get install -y --no-install-recommends cmake g++ libspdlog-dev libyaml-cpp-dev ninja-build \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /src
COPY CMakeLists.txt CMakePresets.json config.yaml ./
COPY K-Drone/ K-Drone/
COPY ClientTest/ ClientTest/
COPY Web/ Web/
RUN cmake --preset Release \
    && cmake --build --preset Release --target Pi5-ControlServer

# 실행 이미지에는 컴파일러 없이 실행 파일과 필요한 라이브러리만 넣는다.
FROM debian:trixie-slim

RUN apt-get update \
    && apt-get install -y --no-install-recommends libspdlog1.15 libyaml-cpp0.8 tzdata \
    && rm -rf /var/lib/apt/lists/*

# 로그는 실행 파일 옆 /app/logs에 남는다. (KPath)
WORKDIR /app
COPY --from=build /src/build/Release/Pi5-ControlServer /src/build/Release/config.yaml ./
COPY --from=build /src/build/Release/Web/ Web/

# root가 아닌 사용자로 실행한다. (compose에서는 logs/ 소유자로 바꾼다)
USER nobody

CMD ["./Pi5-ControlServer"]
