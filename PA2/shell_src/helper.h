/**
 *
 * Fall 2026
 * SWE2024 System Programming Lab
 *
 * helper.h
 *
 * Helper functions for the shell
 *
 */

#ifndef PA2_HELPER_H
#define PA2_HELPER_H

#include "pa2.h"

#include "builtin_commands.h"
#include "job.h"
#include "jobs.h"
#include "parser.h"

/// @brief Returns the bin directory of PA2.
/// @return The bin directory of PA2, or nullptr if an error occurs.
/// @note The returned string must be freed by the caller.
[[nodiscard]] char *get_bin_dir();

/// @brief Returns the home directory of the current user.
/// @return The home directory of the current user, or nullptr if an error occurs.
/// @note The returned string must be freed by the caller.
[[nodiscard]] char *get_home_dir();

status_t interpret(Pipeline *pipeline, Jobs *jobs, char *cmd, status_t last_status);
status_t evaluate(char **cmd, Jobs *jobs, status_t last_status);
bool line_is_empty(const char *line);

status_t run_pipeline(Pipeline *pipeline, Jobs *jobs, char *cmd, status_t last_status);

/// @brief Runs a single built-in command
/// @param command Command to run
/// @param jobs Jobs table
/// @param last_status Last status of the previous command
/// @return Status of the command
status_t run_single_builtin_command(Command *command, Jobs *jobs, status_t last_status);

/// @brief Sets up a pipe for the given process.
/// @param process The process where the pipe will be set up.
/// @param pipefd An array of two integers, storing file descriptors.
/// @return 0 on success, or a non-zero error code on failure.
status_t setup_pipe(Process *process, int pipefd[static 2]);

/// @brief Sets up redirection for the given process.
/// @param process The process where redirection is to be set up.
/// @return 0 on success, or a non-zero error code on failure.
status_t setup_redirection(Process *process);

/// @brief Sets up the stdin and stdout using dup2.
/// @param process The process to set up the stdin and stdout for.
/// @return 0 on success, or a non-zero error code on failure.
status_t dup2_stdio(Process *process);

/////////////////////////// Signals ///////////////////////////

/// @brief Indicates whether a SIGCHLD signal has been received and is pending processing.
extern volatile sig_atomic_t pending_sigchld;

/// @brief Indicates whether a SIGINT signal has been received and is pending processing.
extern volatile sig_atomic_t pending_sigint;

/// @brief Sets the pending_sigint flag to 1 when SIGINT is received.
/// @param signum (Unused) The signal number (SIGINT).
void sigint_handler([[maybe_unused]] int signum);

/// @brief Sets the pending_sigchld flag to 1 when SIGCHLD is received.
/// @param signum (Unused) The signal number (SIGCHLD).
void sigchld_handler([[maybe_unused]] int signum);

/// @brief Handles a pending SIGINT signal.
/// @return 130, indicating that SIGINT was received.
status_t handle_pending_sigint();

/// @brief Handles a pending SIGCHLD by checking for completed processes
/// @return Default value, to be discarded.
status_t handle_pending_sigchld();

#endif
