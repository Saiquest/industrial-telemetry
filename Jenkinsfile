pipeline {
    agent { label 'linux' }
    stages {
        stage('Build and test') {
            steps { sh 'make clean && make test' }
        }
        stage('Sanitizers') {
            steps { sh 'make sanitize' }
        }
    }
}
