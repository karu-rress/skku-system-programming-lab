/**
 *
 * Fall 2026
 * SWE2024 System Programming Lab
 *
 * helper.c
 *
 * Helper functions for the shell
 *
 */

#include "helper.h"

#include <ctype.h>
#include <errno.h>
#include <fcntl.h>
#include <inttypes.h>
#include <libgen.h>
#include <limits.h>
#include <pwd.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <unistd.h>

volatile sig_atomic_t pending_sigchld = 0;
volatile sig_atomic_t pending_sigint = 0;

[[nodiscard]] char *get_bin_dir() {
    char path[PATH_MAX + 1];
    ssize_t len = readlink("/proc/self/exe", path, PATH_MAX);
    if (len == -1) {
        perror("readlink");
        return nullptr;
    }

    path[len] = '\0';

    char *mutable_path = strdup(path);
    if (mutable_path == nullptr) {
        return nullptr;
    }

    char *dir = dirname(mutable_path);
    char *result = strdup(dir);
    free(mutable_path);
    return result;
}

[[nodiscard]] char *get_home_dir() {
    char *directory;

    struct passwd pw;
    char *buffer = malloc(16384);
    struct passwd *result = nullptr;
    getpwuid_r(getuid(), &pw, buffer, 16384, &result);

    directory = result ? strdup(result->pw_dir) : nullptr;

    free(buffer);
    return directory;
}

status_t interpret(Pipeline *pipeline, Jobs *jobs, char *cmd, status_t last_status) {
    if (pipeline->num_commands == 0)
        return 0;

    status_t status;
    if (is_single_builtin_command(pipeline)) {
        status = run_single_builtin_command(pipeline->first_command, jobs, last_status);
    }
    else {
        status = run_pipeline(pipeline, jobs, cmd, last_status);
    }

    return status;
}

status_t evaluate(char **cmd, Jobs *jobs, status_t last_status) {
    Token tokens[MAX_TOKENS];
    tokens[0] = (Token){.type = TOKEN_END, .data = NULL};
    Input input = {0};
    if (lex(*cmd, tokens) != 0) {
        goto cleanup;
    }

    if (parse(tokens, &input, last_status) != 0) {
        goto cleanup;
    }

    Pipeline *pipeline = input.first_command_line;

    while (pipeline != NULL) {
        if (!pipeline_is_empty(pipeline)) {
            last_status = interpret(pipeline, jobs, *cmd, last_status);
        }

        Pipeline *next_pipeline = pipeline->next_command_line;
        pipeline = next_pipeline;
    }

cleanup:
    free_input(&input);
    free_tokens(tokens);
    free(*cmd);
    *cmd = NULL;
    return last_status;
}

bool line_is_empty(const char *line) {
    for (; *line != '\0'; line++) {
        if (!isspace((unsigned char)*line)) {
            return false;
        }
    }
    return true;
}

status_t run_single_builtin_command(Command *command, Jobs *jobs, status_t last_status) {
    status_t status = 0;
    int backup_fds[2] = {dup(STDIN_FILENO), dup(STDOUT_FILENO)};

    Job *job = default_job();
    set_foreground_job(job, jobs);

    Process *process = default_process();
    process->command = command;

    if ((status = setup_redirection(process)) != 0)
        goto cleanup;

    if ((status = dup2_stdio(process)) != 0)
        goto cleanup;

    bool builtin_started = true;
    status = run_builtin_command(command, jobs, last_status);

cleanup:
    if (process->stdin_fd >= 0) {
        close(process->stdin_fd);
        process->stdin_fd = -1;
    }

    if (process->stdout_fd >= 0) {
        close(process->stdout_fd);
        process->stdout_fd = -1;
    }

    // Restore the original stdin and stdout file descriptors
    if (backup_fds[0] >= 0) {
        dup2(backup_fds[0], STDIN_FILENO);
        close(backup_fds[0]);
    }

    if (backup_fds[1] >= 0) {
        dup2(backup_fds[1], STDOUT_FILENO);
        close(backup_fds[1]);
    }

    if (strncmp(command->args[0], "fg", 3) != 0 || !builtin_started) {
        remove_foreground_job(jobs, true);
    }

    free(process);
    return status;
}

status_t setup_pipe(Process *process, int pipefd[static 2]) {
    // Ensure that the process and its next process are valid
    if (process == nullptr || process->next_process == nullptr) {
        errno = EINVAL;
        return EXIT_FAILURE;
    }

    if (pipe(pipefd) < 0) {
        perror("pipe");
        return EXIT_FAILURE;
    }

    process->stdout_fd = pipefd[1];
    process->next_process->stdin_fd = pipefd[0];

    return EXIT_SUCCESS;
}

status_t setup_redirection(Process *process) {
    Command *cmd = process->command;

    // 1. Input redirection (<)
    if (cmd->stdin != nullptr) {
        int fd = open(cmd->stdin, O_RDONLY);
        if (fd < 0) {
            fprintf(stderr, "pa2_shell: %s: %s\n", cmd->stdin, strerror(errno));
            return EXIT_FAILURE;
        }

        if (process->stdin_fd >= 0)
            close(process->stdin_fd);

        process->stdin_fd = fd;
    }

    // 2. Output redirection (>, >>)
    if (cmd->stdout != nullptr) {
        int flags = O_WRONLY | O_CREAT | (cmd->append_stdout ? O_APPEND : O_TRUNC);
        int fd = open(cmd->stdout, flags, 0644);
        if (fd < 0) {
            fprintf(stderr, "pa2_shell: %s: %s\n", cmd->stdout, strerror(errno));
            return EXIT_FAILURE;
        }

        if (process->stdout_fd >= 0)
            close(process->stdout_fd);

        process->stdout_fd = fd;
    }

    return EXIT_SUCCESS;
}

status_t dup2_stdio(Process *process) {
    if (process->stdin_fd >= 0) {
        if (process->stdin_fd != STDIN_FILENO) {
            if (dup2(process->stdin_fd, STDIN_FILENO) < 0) {
                perror("dup2");
                return EXIT_FAILURE;
            }
            close(process->stdin_fd);
        }
        process->stdin_fd = -1;
    }

    if (process->stdout_fd != -1) {
        if (process->stdout_fd != STDOUT_FILENO) {
            if (dup2(process->stdout_fd, STDOUT_FILENO) < 0) {
                perror("dup2");
                return EXIT_FAILURE;
            }
            close(process->stdout_fd);
        }
        process->stdout_fd = -1;
    }

    return EXIT_SUCCESS;
}

void sigint_handler([[maybe_unused]] int signum) {
    pending_sigint = 1;
}

void sigchld_handler([[maybe_unused]] int signum) {
    pending_sigchld = 1;
}

status_t handle_pending_sigint() {
    pending_sigint = 0;
    write(STDOUT_FILENO, "\n", 1);
    return 130;
}

status_t handle_pending_sigchld() {
    status_t status = 0;
    Process *process = nullptr;
    Job *job = nullptr;
    const char *asscmd = nullptr;

    do {
        // Mark the pending_sigchld as handled
        pending_sigchld = 0;

        // Get the next completed job and process
        while ((process = wait_for_any_process(&job)) != nullptr) {
            status = process->info.si_status; // Set status
            if (job != nullptr) {
                if (job->state == JOB_DONE && job->id != 0) {
                    // Remove job from the job table and dispose it
                    asscmd = job->associated_command ? job->associated_command : "";
                    printf("pa2: Job %" PRIu64 ", '%s' has ended\n", job->id, asscmd);
                    remove_job_from_table(job, nullptr);
                    free_job(job);
                }
            }
        }
    } while (pending_sigchld); // If another SIGCHLD was received, loop again
    return status;
}
