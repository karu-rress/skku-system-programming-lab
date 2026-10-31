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
#include <fcntl.h>
#include <inttypes.h>
#include <libgen.h>
#include <limits.h>
#include <pwd.h>
#include <sys/types.h>

volatile sig_atomic_t pending_sigchld = 0;
volatile sig_atomic_t pending_sigint = 0;

/// @brief Resets the signal handlers for the child process to default.
/// @return 0 on success, or a non-zero error code on failure.
static status_t reset_child_signals();

/// @brief Runs a single command
/// @param command The command to run
/// @param jobs The jobs table
/// @param last_status The last status of the previous command
/// @return 0 on success, or a non-zero error code on failure.
status_t run_command(Command *command, Jobs *jobs, status_t last_status);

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
    tokens[0] = (Token){.type = TOKEN_END, .data = nullptr};
    Input input = {0};
    if (lex(*cmd, tokens) != 0)
        goto cleanup;

    if (parse(tokens, &input, last_status) != 0)
        goto cleanup;

    Pipeline *pipeline = input.first_command_line;

    while (pipeline != nullptr) {
        if (!pipeline_is_empty(pipeline))
            last_status = interpret(pipeline, jobs, *cmd, last_status);

        Pipeline *next_pipeline = pipeline->next_command_line;
        pipeline = next_pipeline;
    }

cleanup:
    free_input(&input);
    free_tokens(tokens);
    free(*cmd);
    *cmd = nullptr;
    return last_status;
}

bool line_is_empty(const char *line) {
    for (; *line != '\0'; line++) {
        if (!isspace((unsigned char)*line))
            return false;
    }
    return true;
}

status_t run_pipeline(Pipeline *pipeline, Jobs *jobs, char *cmd, status_t last_status) {
    status_t status = 0;
    Job *job = default_job();
    job->associated_command = strdup(cmd);

    if (pipeline->is_in_background)
        job->state = JOB_BACKGROUND;
    else
        set_foreground_job(job, jobs);

    int pipefd[2];
    int gate_pipe[2] = {-1, -1};
    pipe(gate_pipe);

    Command *current_command = pipeline->first_command;
    Command *next_command = pipeline->first_command->next_command;

    while (current_command != nullptr) {
        Process *process = default_process();

        if (job->first_process == nullptr)
            job->first_process = process;

        else if (job->last_process->next_process != nullptr)
            process = job->last_process->next_process;

        else
            job->last_process->next_process = process;

        job->last_process = process;
        process->command = current_command;

        // Set up the pipe, if there is a next command in the pipeline
        if (next_command != nullptr) {
            if (process->next_process == nullptr)
                process->next_process = default_process();

            if ((status = setup_pipe(process, pipefd)) != EXIT_SUCCESS) {
                if (job->pgid > 0) {
                    kill(-job->pgid, SIGTERM);
                    while (true) {
                        pid_t waited = waitpid(-job->pgid, nullptr, 0);
                        if (waited > 0)
                            continue;
                        if (waited == -1 && errno == EINTR)
                            continue;
                        break;
                    }
                }
                free_job(job);
                return status;
            }
        }

        switch (process->pid = fork()) {
        case -1:
            perror("fork");
            exit(1);

        case 0:
            close(gate_pipe[1]);

            // Restore default signal handlers
            reset_child_signals();

            // Create or join the job's process group
            pid_t child_pgid = (job->pgid == -1) ? getpid() : job->pgid;
            setpgid(0, child_pgid);

            // Pipe setup
            if (process->next_process != nullptr && process->next_process->stdin_fd >= 0) {
                close(process->next_process->stdin_fd);
            }

            char gate_buffer;
            for (;;) {
                ssize_t n = read(gate_pipe[0], &gate_buffer, 1);
                if (n == 0)
                    break;

                if (n < 0 && errno == EINTR)
                    continue;

                if (n < 0) {
                    perror("read");
                    _exit(EXIT_FAILURE);
                }
            }
            close(gate_pipe[0]);

            // Redirect stdin and stdout
            if ((status = setup_redirection(process)) != 0) {
                _exit(status);
            }
            if ((status = dup2_stdio(process)) != 0) {
                _exit(status);
            }

            if (job->state == JOB_FOREGROUND)
                tcsetpgrp(STDIN_FILENO, child_pgid);

            // Run the command
            _exit(run_command(current_command, jobs, last_status));
        }

        // Set the process group ID
        if (job->pgid == -1)
            job->pgid = process->pid;

        setpgid(process->pid, job->pgid);

        if (job->state == JOB_FOREGROUND)
            tcsetpgrp(STDIN_FILENO, job->pgid);

        process->is_running = true;
        job->num_processes++;

        // Close descriptors no longer needed in the parent process
        if (process->stdin_fd >= 0) {
            close(process->stdin_fd);
            process->stdin_fd = -1;
        }
        if (process->stdout_fd >= 0) {
            close(process->stdout_fd);
            process->stdout_fd = -1;
        }

        current_command = next_command;

        if (current_command != nullptr) {
            next_command = current_command->next_command;
        }
    }

    close(gate_pipe[0]);
    gate_pipe[0] = -1;

    if (job->state == JOB_FOREGROUND)
        tcsetpgrp(STDIN_FILENO, job->pgid);

    close(gate_pipe[1]);
    gate_pipe[1] = -1;

    return handle_job(job, jobs);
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

    if (process->stdout_fd >= 0) {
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

static status_t reset_child_signals() {
    struct sigaction sa;
    memset(&sa, 0, sizeof sa);
    sa.sa_handler = SIG_DFL;

    sigaction(SIGINT, &sa, nullptr);
    sigaction(SIGQUIT, &sa, nullptr);
    sigaction(SIGTSTP, &sa, nullptr);
    sigaction(SIGTTIN, &sa, nullptr);
    sigaction(SIGTTOU, &sa, nullptr);
    sigaction(SIGCHLD, &sa, nullptr);

    return EXIT_SUCCESS;
}

status_t run_command(Command *command, Jobs *jobs, status_t last_status) {
    switch (command->type) {
    // Shell built-in commands: cd, pwd, exit, fg, bg, jobs
    case COMMAND_BUILTIN:
        return run_builtin_command(command, jobs, last_status);

    // Implemented commands in PA2: cat, cp, echo, head, mv, rm, tail
    case COMMAND_IMPLEMENTED: {
        char *bin_dir = get_bin_dir();
        if (bin_dir == nullptr) {
            perror("get_bin_dir");
            return EXIT_FAILURE;
        }

        size_t path_len = strlen(bin_dir) + strlen(command->args[0]) + 2; // '/' and '\0'
        char *exec_path = (char *)malloc(path_len);

        snprintf(exec_path, path_len, "%s/%s", bin_dir, command->args[0]);
        execv(exec_path, command->args); // As we have full path, use execv instead of execvp

        // Failed to run command (not found)
        fprintf(stderr, "%s: command not found\n", command->args[0]);
        free(bin_dir);
        free(exec_path);
        return 127;
    }
    default:
        // run other commands (using $PATH)
        execvp(command->args[0], command->args);

        fprintf(stderr, "%s: command not found\n", command->args[0]);
        return 127;
    }
    return EXIT_FAILURE;
}
