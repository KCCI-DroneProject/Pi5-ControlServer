.DEFAULT_GOAL := help
.PHONY: help build run up update down restart logs status

# 컨테이너가 logs/에 쓸 수 있게 지금 사용자로 실행한다. (docker-compose.yml의 user)
# sudo make로 실행해도 root가 아니라 sudo를 부른 사용자로 맞춘다.
export SERVER_UID := $(or $(SUDO_UID),$(shell id -u))
export SERVER_GID := $(or $(SUDO_GID),$(shell id -g))

help: ## 명령 목록
	@grep -E '^[a-z]+:.*##' $(MAKEFILE_LIST) | awk -F ':.*## ' '{printf "  make %-10s %s\n", $$1, $$2}'

build: ## 로컬에서 Debug 빌드
	cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
	cmake --build build

run: build ## 로컬에서 Debug 빌드하고 실행
	./build/Pi5-ControlServer

up: ## Docker로 Release 빌드하고 백그라운드 실행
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
