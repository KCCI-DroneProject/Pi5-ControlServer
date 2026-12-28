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
| `make console` | 실행 중인 서버에 명령 입력. Ctrl+C로 나와도 서버는 계속 돈다 |
| `make build` | Docker 없이 로컬에서 Debug 빌드 |
| `make client` | 테스트 클라이언트로 채팅 서버에 접속. 다른 기기의 서버는 `make client HOST=<주소>` |
| `make run` | Docker 없이 로컬에서 Debug 빌드하고 실행 |

로컬 빌드에 필요한 패키지는 `make build`, `make run`, `make client`가 없을 때만 설치한다. 이때 `sudo` 비밀번호를 물을 수 있다. 설치만 하려면 `make setup`을 쓴다.

Docker 권한 오류가 나면 `sudo usermod -aG docker $USER`를 실행하고 다시 로그인한다.

## 서버 명령

`make console`이나 `make run`으로 연 창에 입력한다.

| 명령 | 설명 |
| --- | --- |
| `help` | 명령 그룹 목록. 그룹 이름(`sys`)만 치면 그 그룹의 명령을 보여준다 |
| `sys version` | 서버 버전 보기 |
| `sys status` | 서버 상태 보기 |
| `sys log on` / `sys log off` | 화면 로그 켜기 / 끄기. 꺼도 경고는 나오고 파일에는 전부 남는다 |
| `net status` | 서버 설정 보기 |
| `net set <udp\|tcp> <ip> <port>` | 서버 설정을 바꾸고 다시 열기 |
| `chat send <message>` | 접속한 클라이언트에게 메시지 보내기 |
| `chat status` | 접속한 클라이언트 보기 |
| `sys quit` | 서버 종료. Docker에서는 자동으로 다시 뜨므로 완전히 끄려면 `make down`을 쓴다 |

명령은 `K-Drone/Commands/Src/`에 `K_RELEASE_COMMAND`로 정의하면 자동으로 등록된다. `K_COMMAND`로 정의하면 Debug 빌드에만 들어가고, Release로 빌드하는 Docker에서는 빠진다. (ESP32-Firmware와 같은 형식)

## 서버 설정

저장소의 `config.yaml`에서 프로토콜, 주소, 포트를 정한다. 고친 뒤 Docker는 `make restart`, 로컬은 `make run`으로 다시 켜면 적용된다.

- 값이 잘못되면 서버가 켜지지 않고 원인이 로그에 남는다. 파일이나 항목이 없으면 기본값(`udp 127.0.0.1:9000`)을 쓴다.
- `net set`으로 바꾼 설정은 저장되지 않고, 재시작하면 `config.yaml`의 값으로 돌아간다.
- `127.0.0.1`은 같은 기기에서만 접속된다. 다른 기기에서 접속하거나 Docker로 실행할 때는 `0.0.0.0`으로 바꾼다.
- UDP는 아직 포트만 열고 받은 데이터를 처리하지 않는다.

## 채팅

TCP일 때만 동작한다. 먼저 `net set tcp 127.0.0.1 9000`을 입력한다. (Docker에서는 `net set tcp 0.0.0.0 9000`)

클라이언트 하나와 대화한다. 한 줄(`\n`)이 메시지 하나다. 받은 메시지는 로그에 `클라이언트: ...`로 나온다.

서버와 클라이언트는 1초마다 빈 줄(`\n`)을 하트비트로 보낸다. 3초 동안 아무것도 받지 못하면 연결을 끊는다. 하트비트를 보내지 않는 `nc` 같은 프로그램은 3초 뒤에 끊긴다.

## 로그

실행 파일 옆의 `logs/KDrone.log`에 5MB씩 최대 3개까지 남는다.

| 실행 방법 | 위치 |
| --- | --- |
| Docker (`make up`) | `logs/` |
| 로컬 (`make run`) | `build/logs/` |

DEBUG 로그는 Debug 빌드에서만 남는다.
