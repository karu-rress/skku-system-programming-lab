/**
 *
 * Fall 2026
 * SWE2024 System Programming Lab
 *
 * job.c
 *
 * Job and Process management for the shell
 *
 */

#include "helper.h"

#include <fcntl.h>

static char *get_info(siginfo_t info);

/////////////////////////////////////////////
//           Process
/////////////////////////////////////////////

[[nodiscard]] Process *default_process() {
    Process *process = (Process *)malloc(sizeof *process);
    *process = (Process){
        .pid = -1,
        .info = {},
        .is_running = false,
        .command = nullptr,
        .stdin_fd = -1,
        .stdout_fd = -1,
        .next_process = nullptr,
    };
    return process;
}

[[nodiscard]] Process *get_process(Process *process, pid_t pid) {
    Process *current_process = process;

    while (current_process != nullptr) {
        if (current_process->pid == pid)
            return current_process;

        current_process = current_process->next_process;
    }
    return nullptr;
}

void print_process(Process *process) {
    if (process == nullptr) {
        printf("NULL\n");
        return;
    }

    char *info_str = get_info(process->info);
    printf(
        "Process(pid: %d,\tinfo: (%s),\tis_running: %s,\tcommand: "
        "%s,\n\tstdin_fd: %d,\tstdout_fd: %d,\tnext_process: %p)\n",
        process->pid, info_str, process->is_running ? "true" : "false",
        process->command ? process->command->args[0] : "NULL", process->stdin_fd,
        process->stdout_fd, (void *)process->next_process);

    free(info_str);
}

void free_process(Process *process) {
    free(process);
}

/////////////////////////////////////////////
//           Job
/////////////////////////////////////////////

[[nodiscard]] Job *default_job() {
    Job *job = (Job *)malloc(sizeof *job);
    *job = (Job){
        .state = JOB_NULL,
        .id = 0,
        .num_processes = 0,
        .pgid = -1,
        .first_process = nullptr,
        .last_process = nullptr,
    };

    return job;
}

[[nodiscard]] const char *job_state_to_string(JobState state) {
    switch (state) {
    case JOB_NULL:
        return "NULL";
    case JOB_FOREGROUND:
        return "FOREGROUND";
    case JOB_BACKGROUND:
        return "BACKGROUND";
    case JOB_STOPPED:
        return "STOPPED";
    case JOB_DONE:
        return "DONE";
    default:
        return "UNKNOWN";
    }
}

void print_job(Job *job) {
    if (job == nullptr) {
        printf("NULL\n");
        return;
    }

    printf(
        "Job(id: %ld,\tstate: %s,\tnum_processes: %ld,\tpgid: %d,\n\t"
        "first_process: %p,\tlast_process: %p,\tassociated_command: %s)\n",
        job->id, job_state_to_string(job->state), job->num_processes, job->pgid,
        (void *)job->first_process, (void *)job->last_process,
        job->associated_command ? job->associated_command : "NULL");
}

void free_job(Job *job) {
    if (job == nullptr) {
        return;
    }

    Process *current_process = job->first_process;
    while (current_process != nullptr) {
        Process *next_process = current_process->next_process;
        free_process(current_process);
        current_process = next_process;
    }
    free(job->associated_command);
    free(job);
}

[[nodiscard]] bool has_completed(Job *job) {
    if (job == nullptr)
        return true;

    if (job->state == JOB_DONE)
        return true;

    for (Process *process = job->first_process; process != nullptr;
        process = process->next_process) {
        bool process_terminated = (process == nullptr || process->info.si_code == CLD_EXITED || process->info.si_code == CLD_KILLED || process->info.si_code == CLD_DUMPED);
        if (process->is_running || !process_terminated) {
            return false;
        }
    }
    job->state = JOB_DONE;
    return true;
}

void set_job_process_state(Job *job, ProcessState state) {
    for (Process *current_process = job->first_process; current_process != nullptr;
        current_process = current_process->next_process) {
        current_process->is_running = (state == PROCESS_RUNNING);
    }
}

////// Helper functions

static char *get_info(siginfo_t info) {
    char *info_str = (char *)malloc(256);
    const char *si_code_str = nullptr;

    switch (info.si_code) {
    case CLD_EXITED:
        si_code_str = "CLD_EXITED";
        break;
    case CLD_KILLED:
        si_code_str = "CLD_KILLED";
        break;
    case CLD_DUMPED:
        si_code_str = "CLD_DUMPED";
        break;
    case CLD_STOPPED:
        si_code_str = "CLD_STOPPED";
        break;
    case CLD_CONTINUED:
        si_code_str = "CLD_CONTINUED";
        break;
    default:
        si_code_str = "UNKNOWN";
        break;
    }

    snprintf(info_str, 256, "si_pid: %d, si_code: %s, si_status: %d",
        info.si_pid, si_code_str, info.si_status);
    return info_str;
}
