/**
 *
 * Fall 2026
 * SWE2024 System Programming Lab
 *
 * pa2.c
 *
 * Main entry point for the shell
 *
 */

#include "helper.h"

#include <ctype.h>
#include <editline/readline.h>
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

#include <limits.h>

/// @brief Resets the signal handlers for the child process to default.
/// @return 0 on success, or a non-zero error code on failure.
static status_t reset_child_signals();

/// @brief Runs a single command
/// @param command The command to run
/// @param jobs The jobs table
/// @param last_status The last status of the previous command
/// @return 0 on success, or a non-zero error code on failure.
status_t run_command(Command *command, Jobs *jobs, status_t last_status);

/// @brief Runs a pipeline of commands
/// @param pipeline The pipeline to run
/// @param jobs The jobs table
/// @param cmd The original command line string
/// @param last_status The last status of the previous command
/// @return 0 on success, or a non-zero error code on failure.
status_t run_pipeline(Pipeline *pipeline, Jobs *jobs, char *cmd, status_t last_status);

int main(int argc, char *argv[]) {
    status_t last_status = 0;
    struct sigaction sa;
    Jobs jobs;

    rl_catch_signals = 0;
    memset(&sa, 0, sizeof sa);
    memset(&jobs, 0, sizeof jobs);
    set_jobs_global(&jobs);

    // The shell should ignore these signals
    sa.sa_handler = SIG_IGN;
    sa.sa_flags = 0;
    sigaction(SIGQUIT, &sa, nullptr);
    sigaction(SIGTTIN, &sa, nullptr);
    sigaction(SIGTTOU, &sa, nullptr);

    // but SIGTSTP needs SA_RESTART flag!
    sa.sa_flags = SA_RESTART;
    sigaction(SIGTSTP, &sa, nullptr);

    // SIGINT and SIGCHLD need appropriate handlers
    sa.sa_handler = sigint_handler;
    sa.sa_flags = 0;
    sigaction(SIGINT, &sa, nullptr);

    sa.sa_handler = sigchld_handler;
    sa.sa_flags = SA_RESTART;
    sigaction(SIGCHLD, &sa, nullptr);

    if (argc > 1) {
        const char *filename = argv[1];
        FILE *file = fopen(filename, "r");
        if (file == nullptr) {
            fprintf(stderr, "pa2sh: %s: %s\n", filename, strerror(errno));
            exit(1);
        }

        size_t len = 0;
        char *line = nullptr;
        while (getline(&line, &len, file) != -1) {
            if (!line_is_empty(line))
                last_status = evaluate(&line, &jobs, last_status);
        }
        // TODO: free?
        // free(line);
        // fclose(file);
    }
    else {
        while (true) {
            char *cmd = nullptr;
            if (pending_sigchld)
                last_status = handle_pending_sigchld();

            if ((cmd = readline("$ ")) == NULL) {
                if (pending_sigint) {
                    last_status = handle_pending_sigint();
                    continue;
                }
                break;
            }

            if (line_is_empty(cmd)) {
                free(cmd);
                continue;
            }

            if (pending_sigchld)
                last_status = handle_pending_sigchld();

            add_history(cmd);
            last_status = evaluate(&cmd, &jobs, last_status);
            if (pending_sigchld)
                last_status = handle_pending_sigchld();
        }
    }

    return last_status;
}

static status_t reset_child_signals() {
    struct sigaction sa;
    memset(&sa, 0, sizeof sa);
    sa.sa_handler = SIG_DFL;

    sigaction(SIGINT, &sa, NULL);
    sigaction(SIGQUIT, &sa, NULL);
    sigaction(SIGTSTP, &sa, NULL);
    sigaction(SIGTTIN, &sa, NULL);
    sigaction(SIGTTOU, &sa, NULL);
    sigaction(SIGCHLD, &sa, NULL);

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

status_t run_pipeline(Pipeline *pipeline, Jobs *jobs, char *cmd, status_t last_status) {
    status_t status = 0;
    Job *job = default_job();
    job->associated_command = strdup(cmd);

    if (pipeline->is_in_background)
        job->state = JOB_BACKGROUND;
    else
        set_foreground_job(job, jobs);

    int pipefd[2];

    Command *current_command = pipeline->first_command;
    Command *next_command = pipeline->first_command->next_command;

    while (current_command != nullptr) {
        Process *process = default_process();

        if (job->first_process == nullptr) {
            job->first_process = process;
        }
        else if (job->last_process->next_process != nullptr) {
            process = job->last_process->next_process;
        }
        else {
            job->last_process->next_process = process;
        }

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
                        pid_t waited = waitpid(-job->pgid, NULL, 0);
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
            // Restore default signal handlers
            reset_child_signals();

            // Create or join the job's process group
            pid_t child_pgid = (job->pgid == -1) ? getpid() : job->pgid;
            setpgid(0, child_pgid);

            // Pipe setup
            if (process->next_process != nullptr && process->next_process->stdin_fd >= 0) {
                close(process->next_process->stdin_fd);
            }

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

        if (current_command != NULL) {
            next_command = current_command->next_command;
        }
    }

    status = handle_job(job, jobs);
    return status;
}
