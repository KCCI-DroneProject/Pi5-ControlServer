// Pi5-JenkinsServer가 push마다 실행한다. 빌드 결과는 Pi5-SlackBotServer가 Slack에 올린다.
// kdrone* 함수는 Pi5-JenkinsServer의 vars/에 있다.
@Library('kdrone') _

pipeline {
    agent any
    options {
        disableConcurrentBuilds()
        buildDiscarder(logRotator(numToKeepStr: '20'))
        timeout(time: 15, unit: 'MINUTES')
    }
    stages {
        stage('Build') {
            steps {
                kdroneNotify 'Pi5-ControlServer', 'started'
                dir('build') { deleteDir() }
                writeFile file: 'build.log', text: ''
                kdroneSh '''
                    cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
                    cmake --build build
                '''
            }
        }
    }
    post {
        always  { kdroneWarnings() }
        cleanup { kdroneNotify 'Pi5-ControlServer' }
    }
}
