.DEFAULT_GOAL := help
.PHONY: help setup submodule build run up update down restart logs status console client

# 컨테이너가 logs/에 쓸 수 있게 지금 사용자로 실행한다. (docker-compose.yml의 user)
# sudo make로 실행해도 root가 아니라 sudo를 부른 사용자로 맞춘다.
export SERVER_UID := $(or $(SUDO_UID),$(shell id -u))
export SERVER_GID := $(or $(SUDO_GID),$(shell id -g))

help: ## 명령 목록
	@grep -E '^[a-z]+:.*##' $(MAKEFILE_LIST) | awk -F ':.*## ' '{printf "  make %-10s %s\n", $$1, $$2}'

PACKAGES := cmake g++ libspdlog-dev libyaml-cpp-dev ninja-build

setup: ## 빌드에 필요한 패키지가 없으면 설치 (build, run, client가 먼저 부른다)
	@dpkg -s $(PACKAGES) >/dev/null 2>&1 || { \
		echo "필요한 패키지를 설치합니다: $(PACKAGES)"; \
		sudo apt-get update && sudo apt-get install -y $(PACKAGES); }

# 저장소에 적힌 커밋으로 맞춘다. 이미 맞으면 네트워크를 쓰지 않는다.
submodule: ## 공용 통신 라이브러리 받기 (build, run, client, up이 먼저 부른다)
	git submodule update --init

build: setup submodule ## 로컬에서 Debug 빌드
	cmake --preset Debug
	cmake --build --preset Debug

run: build ## 로컬에서 Debug 빌드하고 실행
	./build/Debug/Pi5-ControlServer

up: submodule ## Docker로 Release 빌드하고 백그라운드 실행
	docker compose up -d --build

# 받기에 실패하면 여기서 멈춰 기존 서버가 계속 돈다. 받은 Makefile로 실행하려고 make를 다시 부른다.
update: ## 최신 코드를 받아 Docker를 다시 빌드하고 교체
	git pull --ff-only
	$(MAKE) up

down: ## Docker 중지
	docker compose down

restart: ## Docker 재시작
	docker compose restart

logs: ## Docker 로그 보기
	docker compose logs -f

status: ## Docker 상태 보기
	docker compose ps

# 기본 설정이면 Ctrl+C가 서버까지 끄므로, 서버는 두고 콘솔만 빠져나오게 바꾼다.
console: ## Docker 서버에 명령 입력 (help로 목록, Ctrl+C로 나오기)
	docker attach --detach-keys=ctrl-c pi5-controlserver

HOST ?= 127.0.0.1
PROTOCOL ?= udp
client: build ## 테스트 클라이언트로 서버에 메시지 보내기 (다른 기기는 HOST=<주소>, TCP는 PROTOCOL=tcp)
	./build/Debug/ClientTest/ClientTest $(HOST) $(PROTOCOL)
