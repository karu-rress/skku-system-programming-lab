/**
 *
 * Fall 2026
 * SWE2024 System Programming Lab
 *
 * builtin_commands.h
 *
 * Built-in commands for the shell,
 * including `bg`, `cd`, `exit`, `fg`, `jobs`, and `pwd`.
 *
 */

#ifndef _PA2_BUILTIN_COMMANDS_H_
#define _PA2_BUILTIN_COMMANDS_H_

#include "pa2.h"

#include "jobs.h"
#include "parser.h"

/// @brief Execute the `bg` command to move a job to the background.
/// @param command The command structure
/// @param jobs The jobs structure
/// @return 0 on success, or a non-zero error code on failure.
status_t run_bg(Command *command, Jobs *jobs);

/// @brief Execute the `cd` command to change the current working directory.
/// @param command The command structure
/// @return 0 on success, or a non-zero error code on failure.
status_t run_cd(Command *command);

/// @brief Execute the `exit` command to terminate the shell.
/// @param command The command structure
/// @param jobs The jobs structure
/// @param last_status The status of the last command
/// @return The exit status.
status_t run_exit(Command *command, Jobs *jobs, status_t last_status);

/// @brief Execute the `fg` command to move a job to the foreground.
/// @param command The command structure
/// @param jobs The jobs structure
/// @return 0 on success, or a non-zero error code on failure.
status_t run_fg(Command *command, Jobs *jobs);

/// @brief Execute the `jobs` command to list all jobs.
/// @param jobs The jobs structure
/// @return 0 on success, or a non-zero error code on failure.
status_t run_jobs(Jobs *jobs);

/// @brief Execute the `pwd` command to print the current working directory.
/// @param command The command structure
/// @return 0 on success, or a non-zero error code on failure.
status_t run_pwd(Command *command);

/// @brief Execute a built-in command.
/// @param command The command structure
/// @param jobs The jobs structure
/// @param last_status The status of the last command
/// @return 0 on success, or a non-zero error code on failure.
status_t run_builtin_command(Command *command, Jobs *jobs, status_t last_status);

#endif
