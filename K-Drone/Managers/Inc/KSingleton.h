#pragma once

namespace KDrone
{
// 프로그램에 하나만 있어야 하는 매니저의 부모 클래스. ESP32-Firmware의 KSingleton과 같은 형식이다.
template <typename T>
class KSingleton
{
public:
    [[nodiscard]] static T &GetInstance()
    {
        static T instance;
        return instance;
    }

    KSingleton(const KSingleton &) = delete;
    KSingleton &operator=(const KSingleton &) = delete;
    KSingleton(KSingleton &&) = delete;
    KSingleton &operator=(KSingleton &&) = delete;

    [[nodiscard]] virtual bool Init() = 0;
    virtual void Deinit() = 0;

protected:
    KSingleton() = default;
    virtual ~KSingleton() = default;
};
} // namespace KDrone

// KSingleton<ClassName>을 public 상속한 클래스의 private 영역에 선언한다. 밖에서 객체를 만들지 못하게 막는다.
#define K_DECLARE_SINGLETON(ClassName)                                                                                 \
    friend class KSingleton<ClassName>;                                                                                \
    ClassName() = default;                                                                                             \
    ~ClassName() override = default
