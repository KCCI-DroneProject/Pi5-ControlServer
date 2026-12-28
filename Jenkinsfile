// Pi5-JenkinsServer가 빌드하고 결과는 Pi5-SlackBotServer가 Slack에 올린다.
// 단계 구성, 빌드 시점, 알림은 Pi5-JenkinsServer의 vars/kdronePipeline.groovy가 정한다.
@Library('kdrone') _

kdronePipeline(
    project: 'Pi5-ControlServer',
    clean: ['build'],
    debug: '''
        cmake --preset Debug
        cmake --build --preset Debug
    ''',
    release: '''
        cmake --preset Release
        cmake --build --preset Release
    '''
)
