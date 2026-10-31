/**
 *
 * Fall 2026
 * SWE2024 System Programming Lab
 *
 * job.h
 *
 * Job and Process management for the shell
 *
 */

#ifndef _PA2_JOB_H_
#define _PA2_JOB_H_

#include "pa2.h"
#include "parser.h"

/////////////////////////////////////////////
//           Process
/////////////////////////////////////////////

typedef enum {
    PROCESS_NOT_RUNNING,
    PROCESS_RUNNING,
} ProcessState;

typedef struct Process {
    pid_t pid;
    siginfo_t info;
    bool is_running;
    Command *command;
    int stdin_fd;
    int stdout_fd;
    struct Process *next_process;
} Process;

/// @brief Creates a new process with default values.
/// @return A pointer to the newly created process.
/// @note The caller is responsible for freeing the memory.
[[nodiscard]] Process *default_process();

/// @brief Gets a process by its PID.
/// @param process The list of processes to search.
/// @param pid The PID of the process to find.
/// @return A pointer to the process if found, NULL otherwise.
[[nodiscard]] Process *get_process(Process *process, pid_t pid);

/// @brief Prints information about a process.
/// @param process (Nullable) The process to print.
void print_process(Process *process);

/// @brief Frees the memory allocated for a process.
/// @param process The process to free.
void free_process(Process *process);

/////////////////////////////////////////////
//           Job
/////////////////////////////////////////////

typedef enum {
    JOB_NULL,
    JOB_FOREGROUND,
    JOB_BACKGROUND,
    JOB_STOPPED,
    JOB_DONE
} JobState;

typedef struct {
    JobState state;
    uint64_t id;
    uint64_t num_processes;
    pid_t pgid;
    Process *first_process;
    Process *last_process;
    char *associated_command;
} Job;

/// @brief Creates a new job with default values.
/// @return A pointer to the newly created job.
/// @note The caller is responsible for freeing the memory.
[[nodiscard]] Job *default_job();

/// @brief Converts a JobState enum value to string.
/// @param state The JobState value to convert.
/// @return A string representation of the JobState value.
[[nodiscard]] const char *job_state_to_string(JobState state);

/// @brief Prints information about a job.
/// @param job (Nullable) The job to print.
void print_job(Job *job);

/// @brief Frees the memory allocated for the job and its processes.
/// @param job The job to free. If NULL, does nothing.
void free_job(Job *job);

/// @brief Check if a job is NULL or has a state of JOB_NULL.
/// @param job The job to check.
/// @return true if the job is NULL or has a state of JOB_NULL, false otherwise.
[[nodiscard]] static inline bool is_job_null(Job *job) {
    return job == nullptr || job->state == JOB_NULL;
}

/// @brief Checks if all processes in the job have completed.
/// @param job (Nullable) The job to check.
/// @return true if all processes in the job have completed, false otherwise.
[[nodiscard]] bool has_completed(Job *job);

/// @brief Checks if a job has stopped.
/// @param job The job to check.
/// @return true if the job has stopped, false otherwise.
[[nodiscard]] static inline bool has_stopped(Job *job) {
    return job->state == JOB_STOPPED;
}

/// @brief Sets the state of all processes in a job.
/// @param job The job whose processes' state to set.
/// @param state The state to set.
void set_job_process_state(Job *job, ProcessState state);

#endif
