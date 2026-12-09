// Pi5-JenkinsServer가 빌드하고 결과는 Pi5-SlackBotServer가 Slack에 올린다.
// 단계 구성, 빌드 시점, 알림은 Pi5-JenkinsServer의 vars/kdronePipeline.groovy가 정한다.
@Library('kdrone') _

kdronePipeline(
    project: 'Pi5-ControlServer',
    clean: ['build'],
    debug: '''
        cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
        cmake --build build
    ''',
    // Debug와 같은 build/를 쓰면 캐시가 섞이므로 하위 폴더에 따로 빌드한다. clean: build로 같이 지워진다.
    release: '''
        cmake -S . -B build/Release -G Ninja -DCMAKE_BUILD_TYPE=Release
        cmake --build build/Release
    '''
)
