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
| `make client` | 테스트 클라이언트로 서버에 하트비트 패킷(Enter)이나 입력한 줄 보내기. 다른 기기의 서버는 `make client HOST=<주소>`, TCP는 `make client PROTOCOL=tcp` |
| `make run` | Docker 없이 로컬에서 Debug 빌드하고 실행 |

로컬 빌드에 필요한 패키지는 `make build`, `make run`, `make client`가 없을 때만 설치한다. 이때 `sudo` 비밀번호를 물을 수 있다. 설치만 하려면 `make setup`을 쓴다.

Docker 권한 오류가 나면 `sudo usermod -aG docker $USER`를 실행하고 다시 로그인한다.

## 공용 통신 라이브러리

패킷 정의와 직렬화는 서브모듈 `External/Common-NetworkLib`에 있다. 다른 장치와 함께 쓰므로 원본 저장소에서 고친다.

`make build`, `make run`, `make client`, `make up`은 서브모듈도 함께 받는다. `make` 없이 CMake로 빌드하려면 먼저 `git submodule update --init`을 실행한다.

최신 커밋으로 올릴 때는 아래를 실행하고 바뀐 `External/Common-NetworkLib`를 커밋한다.

```bash
git submodule update --remote External/Common-NetworkLib
```

## 서버 명령

`make console`이나 `make run`으로 연 창, 또는 대시보드의 Control 서버 터미널에 입력한다.

| 명령 | 설명 |
| --- | --- |
| `help` | 명령 그룹 목록. 그룹 이름(`sys`)만 치면 그 그룹의 명령을 보여준다 |
| `sys version` | 서버 버전 보기 |
| `sys status` | 서버 상태 보기 |
| `sys log on` / `sys log off` | 화면 로그 켜기 / 끄기. 꺼도 경고는 나오고 파일에는 전부 남는다 |
| `net status` | 서버 설정 보기 |
| `net clients` | 최근에 데이터를 보낸 드론과 브라우저 보기. 끊김으로 보는 시간은 `config.yaml`의 `session`에서 정한다 |
| `net set <udp\|tcp> <ip> <port>` | 드론 서버 설정을 바꾸고 다시 열기 (Debug 빌드만) |
| `sys quit` | 서버 종료 (Debug 빌드만). Release는 Ctrl+C, Docker는 `make down`으로 끈다 |

명령은 `K-Drone/Commands/Src/`에 `K_RELEASE_COMMAND`로 정의하면 자동으로 등록된다. `K_COMMAND`로 정의하면 Debug 빌드에만 들어가고, Release로 빌드하는 Docker에서는 빠진다. (ESP32-Firmware와 같은 형식)

대시보드는 로그인이 없어 등록된 명령을 누구나 실행할 수 있다. 서버를 끄거나 통신을 끊는 명령은 `K_COMMAND`로 정의한다.

## 서버 설정

저장소의 `config.yaml`에서 드론 서버(`drone`)의 이름, 프로토콜, 주소, 포트와 대시보드(`web`)의 이름, 주소, 포트를 정한다. 최대 접속 수와 끊는 시간, 접속자 목록(`session`)의 시간, 로그 레벨(`log`)도 여기서 바꾼다. 대시보드는 HTTP라서 항상 TCP다. 고친 뒤 Docker는 `make restart`, 로컬은 `make run`으로 다시 켜면 적용된다.

- 파일이나 항목이 없거나 값이 잘못되면 서버가 켜지지 않고 원인이 로그에 남는다.
- `net set`으로 바꾼 설정은 저장되지 않고, 재시작하면 `config.yaml`의 값으로 돌아간다.
- `0.0.0.0`은 다른 기기에서도 접속된다. `127.0.0.1`로 바꾸면 같은 기기에서만 접속되고, Docker에서는 밖에서 접속할 수 없다.
- 드론 서버는 Pi5로 온 하트비트(`K_NFY_HEART_BEAT`)와 영상 조각(`K_NFY_SEND_FRAME`)을 해석해 DEBUG 로그로 남긴다. 영상은 아직 합치지 않고, 잘못된 패킷과 모르는 메시지는 버린다. TCP에서 패킷이 아닌 데이터를 보내면 연결을 끊는다.
- 메시지를 추가하려면 `KPacketHandler.cpp`에 처리 함수를 만들고 `handlers`에 메시지 ID와 함께 넣는다.

## 대시보드

브라우저에서 `http://<서버 주소>:8083`을 연다. 실행 시간, 받은 패킷 수, 마지막으로 보낸 쪽을 1초마다 갱신한다.

- 로그인이 없다. 같은 네트워크의 누구나 보고 명령을 입력할 수 있으므로 인터넷에 공개하지 않는다.
- 드론 조종 화면은 키보드(PC)나 터치 조이스틱(모바일) 입력을 화면에만 보여준다. 드론으로 전송하지 않는다. 바꾼 키는 그 브라우저에만 저장된다.
- 왼쪽 위 메뉴에서 관제, OTA, 드론 조종, 터미널을 오간다. Control 서버 터미널은 입력한 명령을 서버에서 실행하고 답을 보여준다. ESP32와 Jetson 터미널은 화면에만 보여주고 아직 전송하지 않는다. OTA의 버전 목록은 `config.yaml`의 `web.fileServer`에 적은 Pi5-FileServer에서 브라우저가 직접 읽는다. 장치로 보내는 기능은 아직 없다.
- 화면은 `Web/index.html`이고, 값은 `/api/status`에서 JSON으로 받는다. Docker에서는 이 파일을 고친 뒤 브라우저만 새로고침하면 바뀐다. `make up`은 C++ 코드를 바꿨을 때만 하면 된다.
- 대시보드 포트를 열지 못해도 드론 통신은 계속한다.

## 로그

실행 파일 옆의 `logs/KDrone.log`에 5MB씩 최대 3개까지 남는다.

| 실행 방법 | 위치 |
| --- | --- |
| Docker (`make up`) | `logs/` |
| 로컬 (`make run`) | `build/Debug/logs/` |

DEBUG 로그는 Debug 빌드에서만 남는다.
