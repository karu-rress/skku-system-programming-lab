/**
 *
 * Fall 2026
 * SWE2024 System Programming Lab
 *
 * builtin_commands.c
 *
 * Built-in commands for the shell,
 * including `cd`, `exit`, `pwd`, `jobs`, `fg`, and `bg`.
 *
 */

#include "builtin_commands.h"

#include <errno.h>
#include <inttypes.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

#include "helper.h"

////////// Helper functions ///////////

/// @brief Normalizes a given absolute path to logical
/// @param path The absolute path to normalize
/// @return The normalized logical path, or nullptr if an error occurs.
/// @note The returned string must be freed by the caller.
static char *logical_path(const char *path);

/// @brief Check if the given path is a valid logical PWD.
/// @param pwd The path to check
/// @return true if the path is a valid logical PWD, false otherwise.
static bool is_valid_logical_pwd(const char *pwd);

static Job *get_job_to_move(Command *command, int64_t else_value);

////////////// Built-in commands //////////////

status_t run_bg(Command *command, Jobs *jobs) {
    if (is_job_table_empty(jobs)) {
        fprintf(stderr, "bg: There are no suitable jobs\n");
        return 1;
    }

    Job *job = get_job_to_move(command, get_highest_stopped_job_id(jobs));
    if (job == NULL)
        return 2;

    printf("Send job %" PRId64 " (%s) to background\n", job->id, job->associated_command);

    set_job_process_state(job, PROCESS_RUNNING);
    job->state = JOB_BACKGROUND;
    kill(-job->pgid, SIGCONT);
    return 0;
}

status_t run_cd(Command *command) {
    char *physical = nullptr;
    char *logical = nullptr;
    char *combined = nullptr;
    char *home = nullptr;
    const char *path = nullptr;

    if (command->num_args > 2) {
        fprintf(stderr, "cd: too many arguments\n");
        return EXIT_FAILURE;
    }

    if (command->num_args == 1 || strcmp(command->args[1], "~") == 0) {
        path = getenv("HOME");
        if (path == nullptr || *path == '\0') {
            home = get_home_dir();
            if (home == nullptr) {
                fprintf(stderr, "cd: HOME not set\n");
                return EXIT_FAILURE;
            }
            path = home;
        }
    }
    else {
        path = command->args[1];
    }

    const char *base = getenv("PWD");

    if (!is_valid_logical_pwd(base)) {
        base = getcwd(nullptr, 0);
    }

    if (path[0] == '/') {
        logical = logical_path(path);
    }
    else {
        size_t path_size = strlen(base) + strlen(path) + 2;
        combined = (char *)malloc(path_size);
        snprintf(combined, path_size, "%s/%s", base, path);
        logical = logical_path(combined);
    }

    // Try to change directory
    if (chdir(logical) < 0) {
        // Error: No such file or directory
        // Error: not a directory | permission denied
        fprintf(stderr, "cd: %s: %s\n", path, strerror(errno));
        free(physical);
        free(logical);
        free(combined);
        free(home);
        return EXIT_FAILURE;
    }

    setenv("PWD", logical, 1);
    free(logical);
    free(physical);
    free(combined);
    free(home);

    return EXIT_SUCCESS;
}

status_t run_exit(Command *command, Jobs *jobs, status_t last_status) {
    bool has_running_jobs = false;
    bool has_stopped_jobs = false;

    if (command->num_args > 2) {
        // More than one argument
        fprintf(stderr, "exit: too many arguments\n");
        return EXIT_FAILURE;
    }

    if (jobs != nullptr) {
        /// TODO: i = 1 is right?
        for (size_t i = 1; i <= jobs->highest_job_id; i++) {
            Job *j = jobs->table[i];
            if (j == nullptr) {
                continue;
            }

            if (j->state == JOB_BACKGROUND) {
                has_running_jobs = true;
                break;
            }
            else if (j->state == JOB_STOPPED) {
                has_stopped_jobs = true;
                break;
            }
        }
    }

    if (has_running_jobs) {
        // Active background jobs exist
        fprintf(stderr, "exit: There are still running jobs\n");
        return EXIT_FAILURE;
    }

    if (has_stopped_jobs || !is_job_table_empty(jobs)) {
        // Job table is not empty
        fprintf(stderr, "There are still jobs active.\n");
        return EXIT_FAILURE;
    }

    if (command->num_args == 1)
        exit(last_status);

    char *ptr;
    long code = strtol(command->args[1], &ptr, 10);
    if (*ptr != '\0' || ptr == command->args[1]) {
        fprintf(stderr, "exit: %s: invalid integer\n", command->args[1]);
        return EXIT_FAILURE;
    }

    if (code < 0 || code > 255)
        code = 255;

    exit((int)code);
}

status_t run_fg(Command *command, Jobs *jobs) {
    remove_foreground_job(jobs, true);

    if (is_job_table_empty(jobs)) {
        fprintf(stderr, "%s: There are no suitable jobs\n", command->args[0]);
        return 2;
    }

    Job *job = get_job_to_move(command, jobs->highest_job_id);

    if (job == NULL) {
        return 2;
    }

    printf("Send job %ld (%s) to foreground\n", job->id, job->associated_command);

    set_foreground_job(job, jobs);
    tcsetpgrp(STDIN_FILENO, job->pgid);
    kill(-job->pgid, SIGCONT);

    return handle_job(job, jobs);
}

status_t run_jobs(Jobs *jobs) {
    if (is_job_table_empty(jobs)) {
        fprintf(stderr, "jobs: There are no jobs\n");
        return 1;
    }

    puts("Job\tGroup\tState\tCommand");
    for (uint64_t i = jobs->highest_job_id; i > 0; i--) {
        Job *job = jobs->table[i];
        if (job == NULL)
            continue;

        if (job->state != JOB_NULL)
            printf("%ld\t%d\t%s\t%s\n", job->id, job->pgid,
                job->state == JOB_BACKGROUND ? "running" : "stopped",
                job->associated_command);
        else {
            fprintf(stderr, "warning: Job %ld is NULL\n", job->id);
            return 1;
        }
    }
    return 0;
}

status_t run_pwd(Command *command) {
    const char *path = nullptr;
    char *physical_path = nullptr;

    if (command->num_args > 2) {
        fprintf(stderr, "pwd: too many arguments\n");
        return EXIT_FAILURE;
    }

    if (command->num_args == 1 || strcmp(command->args[1], "-L") == 0) {
        path = getenv("PWD");
        if (path == nullptr) {
            physical_path = getcwd(nullptr, 0);
            path = physical_path;
        }
    }
    else if (strcmp(command->args[1], "-P") == 0) {
        physical_path = getcwd(nullptr, 0);
        path = physical_path;
    }
    else {
        if (command->args[1][0] == '-')
            fprintf(stderr, "pwd: bad option: %s\n", command->args[1]);
        else
            fprintf(stderr, "pwd: too many arguments\n");

        return EXIT_FAILURE;
    }

    if (path == nullptr) {
        perror("pwd");
        free(physical_path);
        return EXIT_FAILURE;
    }

    printf("%s\n", path);
    free(physical_path);
    return EXIT_SUCCESS;
}

status_t run_builtin_command(Command *command,
    Jobs *jobs, status_t last_status) {
    if (strncmp(command->args[0], "exit", 5) == 0) {
        return run_exit(command, jobs, last_status);
    }
    else if (strncmp(command->args[0], "cd", 3) == 0) {
        return run_cd(command);
    }
    else if (strncmp(command->args[0], "pwd", 4) == 0) {
        return run_pwd(command);
    }
    else if (strncmp(command->args[0], "jobs", 5) == 0) {
        return run_jobs(jobs);
    }
    else if (strncmp(command->args[0], "fg", 3) == 0) {
        return run_fg(command, jobs);
    }
    else if (strncmp(command->args[0], "bg", 3) == 0) {
        return run_bg(command, jobs);
    }
    else {
        fprintf(stderr, "%s: command not found\n", command->args[0]);
    }
    return EXIT_FAILURE;
}

/////////// Helper functions implementation ///////////

static char *logical_path(const char *path) {
    if (path == nullptr || path[0] != '/') {
        return nullptr;
    }

    size_t len = strlen(path);
    char *logical = (char *)malloc(len + 2);
    size_t *marks = calloc(len + 1, sizeof(size_t));
    size_t length = 1;
    size_t depth = 0;

    logical[0] = '/';
    logical[1] = '\0';

    const char *current = path;

    while (*current != '\0') {
        while (*current == '/')
            current++;

        if (*current == '\0')
            break;

        const char *start = current;
        while (*current != '/' && *current != '\0')
            current++;

        size_t component_len = current - start;
        if (component_len == 1 && start[0] == '.')
            continue;

        if (component_len == 2 && start[0] == '.' && start[1] == '.') {
            if (depth > 0) {
                length = marks[--depth];
                logical[length] = '\0';
            }
            continue;
        }

        marks[depth++] = length;

        if (length > 1)
            logical[length++] = '/';

        memcpy(logical + length, start, component_len);
        length += component_len;
        logical[length] = '\0';
    }
    free(marks);
    return logical;
}

static bool is_valid_logical_pwd(const char *pwd) {
    if (pwd == nullptr || pwd[0] != '/')
        return false;

    struct stat pwd_stat;
    struct stat cwd_stat;

    if (stat(pwd, &pwd_stat) < 0 || stat(".", &cwd_stat) < 0)
        return false;

    return pwd_stat.st_dev == cwd_stat.st_dev && pwd_stat.st_ino == cwd_stat.st_ino;
}

static Job *get_job_to_move(Command *command, int64_t else_value) {
    Job *job = NULL;

    if (command->num_args > 1) {
        char *ptr;

        if (command->args[1][0] != '%') {
            int64_t pgid = strtoll(command->args[1], &ptr, 10);
            if (*ptr != '\0') {
                fprintf(stderr, "%s: %s: invalid integer\n", command->args[0], command->args[1]);
                return NULL;
            }
            job = find_job_by_pid(NULL, pgid);
        }
        else {
            int64_t job_id = strtoll(command->args[1] + 1, &ptr, 10);
            if (*ptr != '\0') {
                fprintf(stderr, "%s: %s: invalid integer\n", command->args[0], command->args[1]);
                return NULL;
            }
            job = find_job_by_id(NULL, job_id);
        }
    }
    else {
        job = find_job_by_id(NULL, else_value);
    }

    if (job == NULL) {
        if (command->num_args > 1) {
            fprintf(stderr, "%s: No suitable job: %s\n", command->args[0], command->args[1]);
        }
        else {
            fprintf(stderr, "%s: There are no suitable jobs\n", command->args[0]);
        }
        return NULL;
    }
    return job;
}
