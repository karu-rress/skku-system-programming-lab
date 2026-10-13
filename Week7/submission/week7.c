#include "helper.h"
#include <editline/readline.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

// This function is called then interpret is called.
int parse(Token *tokens, Pipeline *pipeline) {
    pipeline->num_commands = 0;
    pipeline->is_in_background = false;
    size_t pipeline_i = 0;

    pipeline->commands[0] = (Command){
        .args = {NULL},
        .stdin = NULL,
        .stdout = NULL,
        .num_args = 0,
        .append_stdout = false,
    }; // note num_commands is not yet set to 1
    pipeline->commands[1] = (Command){
        .args = {NULL},
        .stdin = NULL,
        .stdout = NULL,
        .num_args = 0,
        .append_stdout = false,
    };

    // TODO: set up pipeline
    // remember that you only need at most 2 commands for this exercise,
    // so commands[1] should be the last one and num_commands should be at most 2
    // 토큰을 순회하면서 pipeline의 command 채우기
    for (int i = 0; tokens[i].type != TOKEN_END; i++) {
        switch (tokens[i].type) {
        case TOKEN_COMMAND:
        case TOKEN_ARGUMENT:
            if (pipeline_i < MAX_PROCESSES_IN_A_JOB) {
                size_t n_args = pipeline->commands[pipeline_i].num_args;
                pipeline->commands[pipeline_i].args[n_args] = tokens[i].data;
                pipeline->commands[pipeline_i].args[n_args + 1] = NULL;
                pipeline->commands[pipeline_i].num_args++;

                if (pipeline->num_commands < pipeline_i + 1) {
                    pipeline->num_commands = pipeline_i + 1;
                }
            }
            break;
        case TOKEN_PIPE:
            if (pipeline_i < MAX_PROCESSES_IN_A_JOB - 1) {
                pipeline_i++;
            }

            break;
        case TOKEN_REDIRECT_IN: // < file
            if (tokens[i + 1].type != TOKEN_END) {
                pipeline->commands[pipeline_i].stdin = tokens[i + 1].data;
                i++;
            }
            break;
        case TOKEN_REDIRECT_OUT: // > file
            if (tokens[i + 1].type != TOKEN_END) {
                pipeline->commands[pipeline_i].stdout = tokens[i + 1].data;
                pipeline->commands[pipeline_i].append_stdout = false;
                i++;
            }
            break;
        case TOKEN_REDIRECT_APPEND: // >> file
            if (tokens[i + 1].type != TOKEN_END) {
                pipeline->commands[pipeline_i].stdout = tokens[i + 1].data;
                pipeline->commands[pipeline_i].append_stdout = true;
                i++;
            }
            break;
        default:
            break;
        }
    }

    return 0;
}

int interpret(Pipeline *pipeline, Job *job) {
    job->num_processes = 0;

    // command 개수에 따라 1개면 redirection이 있느냐에 따라 분기,
    // dup2 이용해서 연결해야 하는데 계속해서 입력받고 출력해야 하는데..
    // stdin stdout 바꾼 다음에 다시 원상복구를 해야 함 (stdin_copy 등 파트에서 되돌리기)
    // command가 두 개 (즉, pipe가 존재)인 경우 pipe 생성 후 실행하기.
    // 2개의 command를 실행하고 난 뒤 부모가 자식 프로세스를 기다려야 함.
    // 파이프 종료도 있어야 함.
    switch (pipeline->num_commands) {
    case 0:
        break;
    case 1:
        Command *command = &pipeline->commands[0];
        int stdin_copy = -2;
        int stdout_copy = -2;

        if (command->stdin != NULL) { // <
            int fd_in = open(command->stdin, O_RDONLY);
            if (fd_in < 0) {
                break;
            }
            stdin_copy = dup(STDIN_FILENO);
            dup2(fd_in, STDIN_FILENO);
            close(fd_in);
        }

        if (command->stdout != NULL) { // > or >>
            int flags = O_WRONLY | O_CREAT | (command->append_stdout ? O_APPEND : O_TRUNC);
            int fd_out = open(command->stdout, flags, 0644);
            if (fd_out < 0) {
                if (stdin_copy != -2) {
                    dup2(stdin_copy, STDIN_FILENO);
                    close(stdin_copy);
                }
                break;
            }
            stdout_copy = dup(STDOUT_FILENO);
            dup2(fd_out, STDOUT_FILENO);
            close(fd_out);
        }

        do_exec(command, false);

        if (stdin_copy != -2) {
            dup2(stdin_copy, STDIN_FILENO);
            close(stdin_copy);
        }

        if (stdout_copy != -2) {
            dup2(stdout_copy, STDOUT_FILENO);
            close(stdout_copy);
        }

        break;
    case 2:
        Command *command1 = &pipeline->commands[0];
        Command *command2 = &pipeline->commands[1];

        pid_t pids[MAX_PROCESSES_IN_A_JOB];
        int pipefd[MAX_PROCESSES_IN_A_JOB];

        if (pipe(pipefd) < 0) {
            perror("pipe");
            break;
        }

        if ((pids[0] = fork()) == 0) {
            close(pipefd[0]);
            dup2(pipefd[1], STDOUT_FILENO);
            close(pipefd[1]);

            // do_exec(command1, false);
            execvp(command1->args[0], command1->args); // using execvp for simplicity...
        }

        if ((pids[1] = fork()) == 0) {
            close(pipefd[1]);
            dup2(pipefd[0], STDIN_FILENO);
            close(pipefd[0]);

            // do_exec(command2, false);
            execvp(command2->args[0], command2->args); // and same here
        }

        close(pipefd[0]);
        close(pipefd[1]);

        waitpid(pids[0], NULL, 0);
        waitpid(pids[1], NULL, 0);

        break;
    default:
        break;
    }
    return 0;
}

int main() {
    [[gnu::unused]] size_t size;
    [[maybe_unused]] char *cmd;

    while (1) {
        char *cmd;

        if ((cmd = readline("$ ")) == NULL)
            break;

        add_history(cmd);
        evaluate(cmd);
        free(cmd);
    }

    return 0;
}
