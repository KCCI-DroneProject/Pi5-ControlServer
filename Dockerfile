FROM debian:trixie-slim AS build

RUN apt-get update \
    && apt-get install -y --no-install-recommends cmake g++ libspdlog-dev libyaml-cpp-dev ninja-build \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /src
COPY CMakeLists.txt CMakePresets.json config.yaml ./
COPY K-Drone/ K-Drone/
COPY ClientTest/ ClientTest/
COPY External/ External/
COPY Web/ Web/
# 빌드 폴더를 Docker 캐시에 남겨 바뀐 소스만 다시 컴파일한다. 캐시는 이미지에 들어가지 않으므로 결과만 꺼낸다.
RUN --mount=type=cache,target=/src/build \
    cmake --preset Release \
    && cmake --build --preset Release --target Pi5-ControlServer \
    && mkdir /out \
    && cp -r build/Release/Pi5-ControlServer build/Release/config.yaml build/Release/Web /out/

# 실행 이미지에는 컴파일러 없이 실행 파일과 필요한 라이브러리만 넣는다.
FROM debian:trixie-slim

RUN apt-get update \
    && apt-get install -y --no-install-recommends libspdlog1.15 libyaml-cpp0.8 tzdata \
    && rm -rf /var/lib/apt/lists/*

# 로그는 실행 파일 옆 /app/logs에 남는다. (KPath)
WORKDIR /app
COPY --from=build /out/ ./

# root가 아닌 사용자로 실행한다. (compose에서는 logs/ 소유자로 바꾼다)
USER nobody

CMD ["./Pi5-ControlServer"]
