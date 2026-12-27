# Pi5-ControlServer

Raspberry Pi 5에서 동작하는 K-Drone 관제 서버. (C++20)

## 명령

| 명령 | 설명 |
| --- | --- |
| `make up` | Docker로 Release 빌드하고 실행 (코드를 바꿨을 때도). Pi를 재부팅해도 다시 뜬다 |
| `make update` | 최신 코드를 받아(`git pull`) 다시 빌드하고 교체 |
| `make restart` | 재시작 |
| `make down` | 중지 |
| `make logs` / `make status` | 로그 / 상태 보기 |
| `make build` | Docker 없이 로컬에서 Debug 빌드 |
| `make run` | Docker 없이 로컬에서 Debug 빌드하고 실행 |

로컬에서 빌드하려면 `sudo apt install cmake g++ ninja-build libspdlog-dev`가 필요하다.

Docker 권한 오류가 나면 `sudo usermod -aG docker $USER`를 실행하고 다시 로그인한다.

## 로그

실행 파일 옆의 `logs/KDrone.log`에 5MB씩 최대 3개까지 남는다.

| 실행 방법 | 위치 |
| --- | --- |
| Docker (`make up`) | `logs/` |
| 로컬 (`make run`) | `build/logs/` |

DEBUG 로그는 Debug 빌드에서만 남는다.
