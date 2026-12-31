// Pi5-JenkinsServer가 빌드하고 결과는 Pi5-SlackBotServer가 Slack에 올린다.
// 단계 구성, 빌드 시점, 알림은 Pi5-JenkinsServer의 vars/kdronePipeline.groovy가 정한다.
@Library('kdrone') _

kdronePipeline(
    project: 'Pi5-ControlServer',
    clean: ['build'],
    release: '''
        cmake --preset Release
        cmake --build --preset Release
        tar -C build/Release -czf build/Release/Pi5-ControlServer.tar.gz Pi5-ControlServer config.yaml Web
    ''',
    // 서버는 실행 파일 옆의 config.yaml과 Web/을 읽으므로 함께 압축해 올린다.
    upload: 'build/Release/Pi5-ControlServer.tar.gz'
)
