#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

enum { N = 10 };
volatile sig_atomic_t ccount = 0;
typedef struct {
    int signal;
    pid_t pid;
} process_info;

process_info process_infos[N];

void handler(int sig) {
    pid_t id;
    // -1: 자식이 죽으면 아무가 거두기
    // NULL: 자식의 종료 상태....이지만 저장 안 하겠다.
    // WNOHANG: 거둘 자식이 없으면 기다리지 말고 0 리턴 (원래는 pid > 0리턴.)
    while ((id = waitpid(-1, NULL, WNOHANG)) > 0)
        process_infos[ccount++] = (process_info){.signal = sig, .pid = id};
}

int main(void) {
    struct sigaction sa;
    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = handler;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = SA_RESTART; // restarts certain system calls if interrupted
    // sa.sa_flags = 0; // will not restart
    sigaction(SIGCHLD, &sa, NULL);

    for (size_t i = 0; i < N; i++)
        if (fork() == 0)
            _exit(0); /* child */
    while (ccount < N)
        pause();
    for (size_t i = 0; i < N; i++)
        printf("Received '%s' signal from pid %d\n",
            strsignal(process_infos[i].signal),
            process_infos[i].pid);
    return 0;
}
