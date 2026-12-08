// Pi5-JenkinsServer가 push마다 실행한다. 빌드 결과는 Pi5-SlackBotServer가 Slack에 올린다.
pipeline {
    agent any
    options {
        disableConcurrentBuilds()
        timeout(time: 15, unit: 'MINUTES')
    }
    environment {
        SLACKBOT_URL = 'http://10.10.16.76:8080'   // Pi5 주소. 컨테이너 안이라 localhost는 안 된다.
        PROJECT = 'Pi5-ControlServer'              // /gem add로 추가한 이름
    }
    stages {
        stage('Build') {
            steps {
                // pipefail이 없으면 빌드가 실패해도 tee 때문에 성공으로 끝난다.
                sh '''#!/bin/bash
                    set -eo pipefail
                    rm -rf build build.log
                    {
                        cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
                        cmake --build build
                    } 2>&1 | tee build.log
                '''
            }
        }
    }
    post {
        always {
            // currentBuild는 Groovy 값이라 환경 변수로 넘긴다.
            withEnv(["BUILD_STATUS=${currentBuild.currentResult}"]) {
                withCredentials([string(credentialsId: 'slackbot-notify-token', variable: 'NOTIFY_TOKEN')]) {
                    sh '''#!/bin/bash
                        message=""
                        if [ "$BUILD_STATUS" = FAILURE ] && [ -f build.log ]; then
                            # 오류 줄과 바로 아래 설명만 뽑는다. 없으면 로그 끝부분을 보낸다.
                            errors=$(grep -E -A 3 'error:|CMake Error|undefined reference|multiple definition' build.log || tail -n 20 build.log)
                            errors=$(printf '%s' "${errors//"$WORKSPACE/"/}" | head -c 3500 | iconv -c -f UTF-8 -t UTF-8)
                            message=$(printf '```\\n%s\\n```' "$errors")
                        fi

                        # last_success_commit: 마지막 성공 이후의 변경을 찾을 때 쓴다. 봇은 아직 읽지 않는다.
                        jq -n --arg status "$BUILD_STATUS" --arg project "$PROJECT" --arg branch "${GIT_BRANCH#origin/}" \
                              --arg commit "$GIT_COMMIT" --arg last "$GIT_PREVIOUS_SUCCESSFUL_COMMIT" \
                              --arg url "$BUILD_URL" --arg message "$message" \
                              '{type:"build", status:($status|ascii_downcase), project:$project, branch:$branch, commit:$commit, last_success_commit:$last, url:$url, message:$message}' |
                        curl -fsS -m 10 -X POST "$SLACKBOT_URL/notify" \
                             -H "Authorization: Bearer $NOTIFY_TOKEN" \
                             -H "Content-Type: application/json" \
                             --data-binary @- || echo "Slack 알림 전송 실패 (빌드 결과에는 영향 없음)"
                    '''
                }
            }
        }
    }
}
