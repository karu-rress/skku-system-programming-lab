# Week 5: Processes

**Make a simple mini shell**
- This program runs in an infinite loop until `exit [status]` is passed.
  - If a number is passed to exit (i. e., `exit 1`), it should exit with that status.
  - If a number outside of the range $[0, 255]$ is passed, exit with 255.
  - If no number is passed, program exits with `EXIT_SUCCESS`.
  - If status is not a number, print `exit: STATUS: invalid integer`.
  - If multiple arguments are passed (i. e., `exit 1 a`), print `exit: too many arguments`.
- The entered command should be executed in a child process with execv* functions like `execvp`.
  - Executable is in `$PATH` or current directory.
  - If the executable does not exist in `$PATH` or the current directory, print `COMMAND: command not found` and the child process should exit with status 127.
- When the program quits, the parent process must wait for all child processes to terminate before terminating.
- Error messages should be printed to stderr, not stdout!

