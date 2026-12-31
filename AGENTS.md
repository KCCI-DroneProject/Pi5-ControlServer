# Pi5-ControlServer 작업 규칙

## 프로젝트
- Raspberry Pi 5(Linux, aarch64)에서 동작하는 K-Drone 제어 서버다. C++20 / g++ / CMake + Ninja.
- 빌드 정의는 `CMakeLists.txt`를 확인한다. 필요한 파일만 읽는다.
- 사용자와의 설명 및 주석은 한국어를 기본으로 하고, 코드 식별자는 영어로 작성한다.

## 폴더 구조
| 경로 | 내용 | 수정 |
| --- | --- | --- |
| `K-Drone/` | 직접 작성하는 코드 (`App/Inc`, `App/Src`, `Utils`) | 자유 |
| `ClientTest/` | 서버를 확인하는 테스트용 클라이언트. 서버 실행 파일에는 넣지 않는다 | 자유 |
| `External/Common-NetworkLib/` | 장치 공용 통신 프로토콜(Git 서브모듈). 패킷 정의와 직렬화는 여기 것을 쓴다 | 원본 저장소에서만 |
| `build/` | CMake 빌드 산출물 | 커밋하지 않는다 |

- `K-Drone/` 폴더는 `CMakeLists.txt`의 `KDRONE_SOURCES`(소스, `폴더/*.cpp` 형태), `KDRONE_INCLUDE_DIRS`(헤더) 목록에 등록한다. 등록된 소스 폴더 안의 `.cpp`는 자동 포함되므로 파일 추가 때는 CMake를 수정하지 않고, 새 폴더를 만들 때만 목록에 추가한다.
- 표준·시스템 헤더(`<string>`, `<poll.h>` 등)는 `CMakeLists.txt`의 `target_precompile_headers`(PCH)에만 추가하고, `.h`와 `.cpp`에는 include하지 않는다. 프로젝트 헤더와 외부 라이브러리(spdlog 등) 헤더는 PCH에 넣지 않고 직접 include한다.

## 코딩 컨벤션
C++20까지 사용한다. "내가 알던 C++이 아닌데" 싶으면 모던 C++을 쓰면 된다.

### 이름 규칙
| 대상 | 규칙 | 예시 |
| --- | --- | --- |
| 네임스페이스 | `KDrone` 하나로 통합. 안에 네임스페이스를 또 만들지 않는다 | `namespace KDrone { ... }` |
| 변수·멤버 변수 | camelCase | `xPos`, `yPos`, `zPos` |
| 매개변수 | 정수·enum 등 값으로 복사하는 매개변수는 접두사 없이 camelCase. 참조·포인터·뷰(`span`, `string_view`)는 읽기만 하면 `in`, 함수가 값을 채우면 `out`, 읽고 고치면 `inOut` 접두사 + PascalCase | `port`, `inPacket`, `outPacketSize`, `inOutConnection` |
| 멤버를 초기화하는 생성자 매개변수 | 멤버 이름 앞에 `_`를 붙임 | `KPoint(const int _xPos) : xPos(_xPos)` |
| 함수·멤버 함수 | PascalCase | `GetXPos()`, `SetSpeed()` |
| 이벤트 함수 | 함수 규칙 + `On` 접두사 | `OnCollision()`, `OnLowBattery()`, `OnSignalLost()` |
| 클래스·구조체 | `K` + PascalCase | `KPoint`, `KMotor` |
| 상수 | 대문자 + SNAKE_CASE | `STM_VERSION`, `PI` |
| `KDefine.h`의 공통 상수 | 상수 규칙 + `K_` 접두사 | `K_CONFIG_FILE_PATH`, `K_LOG_FILE_PATH` |
| 모듈 파일 | 클래스명과 일치하는 `.h` / `.cpp` 짝 | `KMotor.h`, `KMotor.cpp` |

- 한 `.cpp`에서만 쓰는 함수와 변수는 익명 네임스페이스 대신 `static`을 붙인다. `constexpr` 상수는 붙이지 않아도 된다.
- 인덱스처럼 바로 의미가 보이는 숫자는 상수화하지 않는다. 의미가 드러나지 않는 숫자는 알아보기 쉬운 이름의 상수로 만든다.

### 하지 말아야 할 것
- `new` / `delete`로 직접 동적 할당하지 않는다. `std::unique_ptr`(`std::make_unique`), `std::shared_ptr`(`std::make_shared`)를 쓴다.
- `mutex`를 `lock()` / `unlock()`으로 직접 다루지 않는다. 중괄호 블록 안에 `std::scoped_lock`을 선언해 범위를 끝으로 해제한다. (RAII)
- C 스타일 `NULL`, `0`을 널 포인터로 쓰지 않는다. `nullptr`을 쓴다.
- 매크로 함수를 만들지 않는다. `inline`(또는 `constexpr`) 함수를 쓴다. 상수도 매크로보다 `const` / `constexpr`을 우선한다.
- `typedef struct`를 쓰지 않는다. `struct KPoint { ... };`로 선언한다.
- `auto`를 남발하지 않는다. 누가 봐도 타입을 추적할 수 있을 때(범위 기반 for, `make_unique` 결과, 반복자 등)만 쓴다.

### 하면 좋은 것
- 값이 변하지 않는 변수와 매개변수, 멤버를 바꾸지 않는 멤버 함수에는 `const`를 붙인다.
- 컴파일 타임에 정해지는 값과 함수는 `constexpr`로 만든다.
- 헤더에는 그 헤더가 직접 쓰는 프로젝트·외부 라이브러리 헤더만 include하고, 가능하면 필요한 헤더는 소스 파일에서 include한다. 포인터·참조만 쓰면 전방 선언을 활용한다. (상호 참조 방지)
- 상속 관계의 부모 클래스에는 `virtual` 소멸자를 붙인다. 상속하지 않을 클래스는 `final`을 붙인다. 재정의 함수에는 `override`를 붙인다.
- 복사 생성자·복사 대입이 필요 없으면 `= delete`로 삭제한다.
- 상황에 맞는 애트리뷰트를 쓴다. (`[[nodiscard]]`, `[[maybe_unused]]`, `[[fallthrough]]`, `[[likely]]` 등)
- 템플릿에는 `concept` / `requires`로 제약을 건다.
- 문자열 조립은 `std::format`을 쓴다.
- 크기가 고정된 배열은 `std::array`, 가변 배열은 `std::vector`를 쓴다.

### 형식
- 헤더는 `#pragma once`를 사용한다. `.cpp` 파일에는 넣지 않는다.
- 들여쓰기는 공백 4칸, 중괄호는 여는/닫는 중괄호를 각각 독립된 줄에 둔다. 형식은 `.clang-format`을 따른다.
- 예외로 getter처럼 본문이 한 줄인 멤버 함수는 `.cpp`로 빼지 않고 헤더의 클래스 안에 괄호까지 한 줄로 쓴다. 120자를 넘으면 `.cpp`에 둔다.
- 새로 작성하거나 수정하는 코드에만 적용하고, 관련 없는 기존 코드를 재포맷하지 않는다.

```cpp
// KPoint.h
#pragma once

namespace KDrone
{
constexpr float PI = 3.14f;

class KPoint final
{
public:
    KPoint(const int _xPos, const int _yPos);
    KPoint(const KPoint&) = delete;
    KPoint& operator=(const KPoint&) = delete;

    [[nodiscard]] int GetXPos() const { return xPos; }
    [[nodiscard]] int GetYPos() const { return yPos; }

    void OnCollision();

private:
    int xPos;
    int yPos;
};
} // namespace KDrone
```

```cpp
// KPoint.cpp
#include "KPoint.h"

namespace KDrone
{
static std::mutex pointMutex;

void KPoint::OnCollision()
{
    {
        std::scoped_lock lock(pointMutex);
        xPos = 0;
    }
    std::cout << std::format("collision at ({}, {})\n", xPos, yPos);
}
} // namespace KDrone
```

## 최소 구현 원칙 — Ponytail 기반
공식 원칙: https://github.com/DietrichGebert/ponytail/blob/main/AGENTS.md
이 문서는 프로젝트용 요약 규칙이며 플러그인 설치나 훅·명령어 활성화를 의미하지 않는다.

- 요구사항을 완전히 만족하는 가장 작은 변경을 선택한다. 요청하지 않은 기능, 미래용 옵션, 래퍼, 추상화 계층은 추가하지 않는다.
- 기존 프로젝트 구현 → C++ 표준 라이브러리 → Linux/POSIX API → 필요한 최소 직접 구현 순서로 검토한다. 몇 줄을 줄이려고 의존성을 추가하지 않는다.
- 줄 수보다 가독성과 정확성을 우선한다. 난해한 한 줄 표현, 템플릿·매크로 남용, 의미 없는 축약을 피한다.
- 변경 전에 호출부와 영향을 받는 코드를 검색한다. 공통 원인을 한 곳에서 고치고 필요한 연결부까지 완료한다.
- 입력 검증, 오류 처리, 타임아웃, 페일세이프(통신 두절 시 드론 정지 명령 등), 스레드 안전성은 간결화를 이유로 제거하지 않는다.
- 주석은 코드로 드러나지 않는 이유를 짧게 설명한다. 알려진 임시 제약은 `TODO: <할 일>. <지금의 제약>`으로 기록한다.
- 검색은 `rg`(없으면 `grep -rn`)로 범위를 좁히고, 이미 확인한 내용을 불필요하게 다시 읽지 않는다. 문서·로그·답변은 필요한 정보 위주로 유지한다.

## 서버 구현 규칙
- 스레드 간 공유 데이터는 `std::mutex` + `std::scoped_lock` 또는 `std::atomic`으로 보호한다. 락을 잡은 채로 블로킹 I/O나 긴 연산을 하지 않는다.
- 스레드는 `std::jthread`를 우선하고, 종료는 `std::stop_token`으로 처리한다. `detach()`하지 않는다.
- 대기는 바쁜 루프 대신 `std::this_thread::sleep_for`, `std::condition_variable` 등을 쓴다. 시간 값은 `std::chrono` 타입으로 다룬다.
- 소켓·파일 디스크립터 등 OS 자원은 RAII 클래스로 감싸 소멸자에서 해제한다.
- 드론으로 나가는 제어 명령에 영향을 주는 변경은 초기값과 오류·통신 두절 시 안전 상태를 확인한다.

## 검증 및 보고
- 코드 변경 후 `cmake --preset Debug` → `cmake --build --preset Debug`로 빌드를 확인한다.
- 새 경고를 남기지 않는다. (`-Wall -Wextra -Wpedantic`) 문서만 바꾼 경우 빌드는 생략해도 된다.
- 드론·하드웨어 연동 동작은 직접 확인할 수 없으므로, 실기에서 확인해야 할 항목을 보고에 명시한다.
- 사용자 변경을 보존하고, 완료 전에 diff를 확인해 작업 범위 밖 변경이 없는지 살핀다.
- 결과는 변경 내용과 검증 결과를 간결하게 보고한다. 확인하지 못한 동작과 실제 남은 제약이 있으면 명시한다.
