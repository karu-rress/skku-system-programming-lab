#include <editline/readline.h> // readline, add_history
#include <errno.h> // errno
#include <stdio.h> // printf
#include <stdlib.h> // free
#include <string.h> // strtok_r, sprintf
#include <sys/wait.h> // waitpid
#include <unistd.h> // execv
#if __has_include(<editline/history.h>)
#include <editline/history.h> // add_history, but this file is legacy
#endif

#define MAX_ARGS 100

enum RETURN_CODE {
    READLINE_EXIT = -1,
    SUCCESS,
    PARSE_ARGS_ERROR,
    EVALUATE_ERROR,
    FORK_ERROR,
};

// ========== Helper functions ==========

/// @brief Saves input to cmd
/// @param cmd command string array
/// @return READLINE_EXIT on EOT, SUCCESS on success
int get_input(char **cmd);

/// @brief parses cmd into args
/// @param cmd command string
/// @param args argument array
/// @return PARSE_ARGS_ERROR on failure, SUCCESS on success
int parse_args(char *cmd, char *args[]);

/// @brief Evaluates the command and executes it
/// @param args argument array
/// @return RETURN_CODE, or exits the program
int evaluate(char *args[]) {
    // ========= Built-in command: exit =========
    if (strcmp(args[0], "exit") == 0) {
        if (args[1] == NULL) { // no number is passed
            exit(EXIT_SUCCESS);
        }
        if (args[2] != NULL) { // more than one argument is passed, keep running
            fprintf(stderr, "exit: too many arguments\n");
            return EVALUATE_ERROR;
        }

        char *endptr;
        long status = strtol(args[1], &endptr, 10); // atoi cannot detect errors
        if (*endptr != '\0') {
            fprintf(stderr, "exit: %s: invalid integer\n", args[1]);
            return EVALUATE_ERROR;
        }
        exit((status < 0 || status > 255) ? 255 : (int)status);
    }

    // ========= External command =========
    pid_t pid = fork();
    if (pid < 0) {
        fprintf(stderr, "fork failed\n");
        return FORK_ERROR;
    }
    else if (pid == 0) { // child process
        // if execvp fails, print error message
        if (execvp(args[0], args) < 0) {
            if (errno == ENOENT) {
                fprintf(stderr, "%s: command not found\n", args[0]);
                exit(127);
            }
            else {
                fprintf(stderr, "execvp failed: %s\n", strerror(errno));
                exit(EXIT_FAILURE);
            }
        }
    }
    else { // parent process
        int status;
        waitpid(pid, &status, 0);
    }

    return SUCCESS;
}

int main() {
    int result = SUCCESS;

    do {
        char *cmd = NULL;

        result = get_input(&cmd);

        if (cmd == NULL)
            goto loop_end;

        char *args[MAX_ARGS];

        if (((result = parse_args(cmd, args)) != SUCCESS))
            goto loop_end;

        result = evaluate(args);
    loop_end:
        free(cmd);
    } while (result != READLINE_EXIT);

    return 0;
}

// ========== Helper functions ==========

int get_input(char **cmd) {
    if ((*cmd = readline("$ ")) == NULL) { // the memory allocated by readline must be freed
        return READLINE_EXIT;
    }
    if (**cmd == '\0') {
        free(*cmd);
        *cmd = NULL;
    }
    else
        add_history(*cmd);
    return SUCCESS;
}

int parse_args(char *cmd, char *args[]) {
    char *save_ptr;
    char *ptr = strtok_r(cmd, " ", &save_ptr);
    int i = 0;

    while (ptr != NULL) {
        if (i >= MAX_ARGS - 1) {
            fprintf(stderr, "Error: Too many arguments\n");
            return PARSE_ARGS_ERROR;
        }
        args[i++] = ptr;
        ptr = strtok_r(NULL, " ", &save_ptr);
    }

    args[i] = NULL;
    return SUCCESS;
}
