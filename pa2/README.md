# PA2

Final goal is to create a shell with signal, redirection and pipe support.

**Organization:**
```
pa2/
├── Makefile
├── executables_src/
├── shell_src/
├── build/
└── bin/
```
- When `make` is called, it should compile all the binaries to `bin/`.

## Part 1: Executables

- The first goal is to implement 6 executables found in GNU Core Utilities (coreutil)
  - `head`
  - `tail`
  - `cat`
  - `cp`
  - `mv`
  - `rm`
- Although the executables you will implement are simplified, most of the details are based on the man page of these executables, so you can refer to these if needed.

**Running commands in shell**
- If a command has `[something]`, this means that the parameter is optional.
  - When the file is optional (i.e., `[FILE]`), the command must read standard input instead.
- If argument has `...`, it means more than one argument can be passed.
- Your shell should be able to run executables in `PATH` and `pa2_*` executables in the `bin/` directory without specifying the file path.
- You should keep track of the exit status of when executing.
- If the passed executable `EXECUTABLE` does not exist, print `EXECUTABLE: command not found` to standard error and set the status code as 127.

**Handling errors**
- When an error occurs in the program you implement, you have to print a message to the standard error.
- The actual message format would be mentioned on the slide for the command, but the format for most errors is `command: ERROR MESSAGE FROM STRERROR`.
  - If you encounter any other error not found in the Error section of the command, print `command: %s`, where the string is the return value of `strerror()`.
- The message format is based on the error handling of the actual commands, so please refer to that as well if needed.
- You can ignore edge cases that do not set errnoif they are not specified in the command section (i.e., multiple arguments)

### Programs

**head**
- `pa2_head [OPTION] [FILE]`
- Prints the first 10 lines of a `FILE` to standard output.
- If the file has fewer than 10 lines, it will print the whole file without any padding.
- If no `FILE` is provided, or `FILE` is `-`, read standard input.
- `-n NUM` prints up to `NUM` lines instead of 10.
- It is guaranteed that `NUM` is not negative.
- When `FILE` does not exist, print `pa2_head: cannot open 'FILE' for reading: No such file or directory`.
- When `FILE` is a directory, print `pa2_head: error reading 'FILE': Is a directory`.
- When `NUM` is not a number, print `pa2_head: invalid number of lines: 'NUM'`.

**tail**
- `pa2_tail [OPTION] [FILE]`
- Prints the last 10 lines of a `FILE` to standard output.
- If the file has fewer than 10 lines, it will print the whole file without any padding.
- If no `FILE` is provided, or `FILE` is `-`, read standard input.
- `-n NUM` prints up to `NUM` lines instead of 10.
- It is guaranteed that `NUM` is not negative.
- When `FILE` does not exist, print `pa2_tail: cannot open 'FILE' for reading: No such file or directory`.
- When `FILE` is a directory, print `pa2_tail: error reading 'FILE': Is a directory`.
- When `NUM` is not a number, print `pa2_tail: invalid number of lines: 'NUM'`.

**cat**
- `pa2_cat [FILE]...`
- Concatenate `FILE`(s) to standard output.
- Note for concatenation: Do not add a newline or space when concatenating. Just print the contents of the files as is.
- You do not need to consider the maximum size of the files.
- If no `FILE` is provided, or `FILE` is `-`, read standard input.
- When a file does not exist, print `pa2_cat: FILE: No such file or directory`.
- When the file is a directory, print `pa2_cat: FILE: Is a directory`.
- When you don’t have permissions to open a file, print `pa2_cat: FILE: Permission denied`.

**cp**
- `pa2_cp SOURCE DEST`
- `pa2_cp SOURCE... DIRECTORY`
- Copy `SOURCE` to `DEST`. If `DEST` exists and it is a file, overwrite `DEST` completely.
- If it is an existing `DIRECTORY`, copy multiple `SOURCE`(s) to `DIRECTORY`.
- Ignore cases when `SOURCE` is a directory. `SOURCE` is guaranteed to be a file.
- When no arguments are passed, print `pa2_cp: missing file operand`.
- When only one argument is passed, print `pa2_cp: missing destination file operand after 'SOURCE'`.
- When a file does not exist, print `pa2_cp: cannot stat 'FILE': No such file or directory`.
- When target directory does not exist, print `pa2_cp: cannot create regular file 'DIRECTORY': Not a directory`.
- When target directory is not a directory, print `pa2_cp: cannot stat 'DIRECTORY': Not a directory`.
- When a directory cannot be accessed, print `pa2_cp: cannot create regular file 'TARGET': Permission denied`.
- When the `SOURCE` and `TARGET` are the same, print `pa2_cp: 'SOURCE' and 'TARGET' are the same file`.

**mv**
- `pa2_mv SOURCE DEST`
- `pa2_mv SOURCE... DIRECTORY`
- Rename `SOURCE` to `DEST`. If `DEST` exists and it is a file, overwrite `DEST` completely.
- If it is an existing `DIRECTORY`, move multiple `SOURCE`(s) to `DIRECTORY`.
- `SOURCE` can be a directory as well.
  - When handling errors, print just the basename (`foo.txt` instead of `/.../.../foo.txt` or `bar/foo.txt`)
- `TARGET`: DEST or DIRECTORY/basename(SOURCE)
- When no arguments are passed, print `pa2_mv: missing file operand`.
- When only one argument is passed, print `pa2_mv: missing destination file operand after 'SOURCE'`.
- When a file does not exist, print `pa2_mv: cannot stat 'SOURCE': No such file or directory`.
- When target directory does not exist, print `pa2_mv: cannot move 'SOURCE' to 'DIRECTORY': Not a directory`.
- When target directory is not a directory, print `pa2_mv: cannot stat 'DIRECTORY': Not a directory`.
- When a directory cannot be accessed, print `pa2_mv: cannot move 'SOURCE' to 'TARGET': Permission denied`.
- When the `SOURCE` and `TARGET` are the same, print `pa2_mv: 'SOURCE' and 'TARGET' are the same file`.
- When the `DIRECTORY` is a subdirectory of `SOURCE`, print `pa2_mv: cannot move 'SOURCE' to a subdirectory of itself, 'TARGET'`.

**rm**
- `pa2_rm FILE...`
- Remove `FILE`(s).
- If an errors occur for one file, the other files should still be removed.
- No need to consider users not having sufficient permissions to delete the file(s).
- When no arguments are passed, print `pa2_rm: missing operand`.
- When a file does not exist, print `pa2_rm: cannot remove 'FILE': No such file or directory`.
- When a file is a directory, print `pa2_rm: cannot remove 'FILE': Is a directory`.

## Part 2: Extending the Shell

- Create shell with pipe & redirection support, signals, and job control.
- Adding other built-in commands (`bg`, `fg`, `jobs`, `cd`, `exit`, `pwd`)

### Shell

- Reads user input, evaluates input, then returns result.
  - When evaluating input, shell can first lex input, and then parse the result to easily execute the commands later.
  - Input can contain up to 200 bytes.
  - Whitespace in input is ignored.
- For PA2, you will be implementing a shell that is based on bash and fish.
  - Thus, you can use bash to test the behaviour of your shell but note that not all features in bash are found in your shell (e.g. setting variables, conditionals, loops, etc.)

**Grammar**
  - The inputs passed to the shell follow this grammar:
```ebnf
input ::= pipeline ["&"];
pipeline ::= commands {"|" commands};
commands ::= command [redirection_in_operator pathname]
[redirection_out_operator pathname];
redirection_in_operator ::= "<" ;
redirection_out_operator ::= ">" | ">>" ;
command ::= (executable | builtin) {arg} ;
arg ::= option | option_with_argument | argument | variable ;
executable ::= prefixed_self_implemented_executable | pathname ;
prefixed_self_implemented_executable ::= "pa2_" self_implemented_executable ;
self_implemented_executable ::= "head" | "tail" | "cat" | "cp" | "mv" | "rm" ;
builtin ::= "cd" | "pwd" | "exit" | "fg" | "bg" | "jobs";
variable ::= "$" variable_name | "~";
```
- Input is made up of multiple pipelines.
- Command is a linked list.

**Pipeline**
- Set of concurrent process called subprocess that are connected through standard streams.
- Implemented using pipes.
- Associated with a job.
- `command1 | command2 | command3`
  - `command1`'s input is STDIN (or shell or redirected STDIN)
  - `command1`'s output is `command2`'s input.
  - `command2`'s output is `command3`'s input.
  - `command3`'s output is STDOUT (of shell or redirected STDOUT)
- All of these commands are running concurrently.

**Pipe**
- Short counts are very normal in pipes as seen in the previous example.
  - When data is available in STDIN, programs will usually process that and then read STDIN again if applicable.
- If we have `a | b`,
  - What happens if a terminates while b is waiting for input?
    - `b` will wait for an input and see that the pipe has been closed.
  - What happens if b terminates and a attempts to write to the pipe?
    - `a` will receive SIGPIPE and terminate.

**Redirection**
- Input redirection (`<`)
  - Replaces standard input of process with file in `[pathname]`.
- Output redirection (`>`, `>>`)
  - Replaces standard output of process with file in `[pathname]`.
  - If redirected with `>`, the file is initialized and rewritten.
  - If redirected with `>>`, append from the end of file (if it exists)
- If an error occurs due to the file, print `pa2_shell: pathname: strerr(errno)`.

### Job Control

**Terminology**
- **Job**: "A set of processes, comprising a shell pipeline, and any processes descended from it, that are all in the same process group." - POSIX Issue 7
- Job can be a background group or foreground group.
- Job can have one or more concurrent process(es) via a pipeline (`|`).
- A job table is used to keep track of all the jobs, which has a limit of 8192.
- Note that this means that shell PGID != Job PGID.

**Session in shells**
- Collection of one or more process groups.
  - Session can have a single terminal.
    - This terminal is called a controlling terminal.
  - Process group within a session can be divided into:
    - A single **foreground** process group
    - One or more **background** process groups

**Foreground processes**
- Synchronous commands
  - Normal jobs that run in the foreground and control the terminal -> the shell no longer runs in the foreground.
  - The exit status is the status of the last command.

**Background processes**
- `&` (asynchronous commands)
  - `&` can be added to the end of a job to make run in the background (i.e., shell does not wait for the job to finish).
  - Returns 0 as an exit status.

**Signals**
- Sent to all processes in process group.
- If a job is currently running, the shell is running in the background, so it cannot receive terminal-associated signals (`SIGINT`, `SIGTSTP`). However, it can still receive `SIGCHLD`, which means a child has been stopped or terminated.
  - This signal can be used to handle (completed/stopped) jobs.
- Use macros `WIFEXITED`, `WIFSIGNALED` along with `WTERMSIG`, and `WIFSTOPPED` along with `WSTOPSIG` to determine if the process has terminated without a signal, terminated due to a signal like `SIGINT`, or stopped due to a signal like `SIGTSTP`.
- The shell should not terminate/stop when the shell receives these signals:
  - Ignored signals: `SIGQUIT`, `SIGTSTP`, `SIGTTIN`, `SIGTTOU`
  - Special behaviour: `SIGCHLD`, `SIGINT`
    - When `SIGINT` is pending, print a newline.
    - When `SIGCHLD` is pending, reap child processes and update job status.
    - If job is a background job and job has completed, print `pa2: Job JOB_ID, ‘associated command’ has ended`, and then remove the job from the job table and free it.
  - `SIGTSTP` and `SIGCHLD` should be set up with `SA_RESTART` for the `sa.sa_flags` instead of `0`.
    - However, the child processes should still receive these signals (`SIG_DFL`).

**bg**
- `bg [JOB NUMBER...]`
- bg sends jobs to the background, resuming them if they are stopped.
- If `JOB NUMBER` is not passed, the most recent job would be put in the background.
- `JOB NUMBER` format: `%1`, `%2`, `%3`, etc.
- Print `Send job n to background`.
- If the job does not exist, print `bg: No suitable job: JOB NUMBER`.
- If the job is not a number, print `bg: JOB NUMBER: invalid integer`.
- If the job table is empty, print `bg: There are no suitable jobs`.

**fg**
- `fg [JOB NUMBER...]`
- `fg` sends jobs to the foreground, resuming them if they are stopped.
- If `JOB NUMBER` is not passed, the most recent job would be put in the foreground.
- `JOB NUMBER` format: `%1`, `%2`, `%3`, etc.
- If there are no jobs that can be put in the foreground, print `pa2_shell: fg: current: no such job`.
- If the given job is invalid, print `pa2_shell: fg: JOB NUMBER: no such job`.
- If the job does not exist, print `fg: No suitable job: JOB NUMBER`.
- If the job is not a number, print `fg: JOB NUMBER: invalid integer`.
- If the job table is empty, print `fg: There are no suitable jobs`.

**jobs**
- `jobs`
- `jobs` prints a list of the currently running jobs and their status.
- Header: `Job\tGroup\tState\tFirst command`

**pwd**
- `pwd [OPTION]`
- Outputs the current working directory.
- `-L`: prints logical directory (`getenv("PWD")`)
- `-P`: prints physical directory (`getcwd()`)
- Prints the logical directory by default.

**cd**
- `cd [DIRECTORY]`
- `cd` changes the current working directory.
- If `DIRECTORY` is not passed or `arg[1]` is `~`, change the directory to the home directory (i.e., `getenv("HOME")`).
- When directory does not exist, print `cd: DIRECTORY: No such file or directory`.

**exit**
- `exit [CODE]`
- exits the shell with `CODE` if given.
- If code is outside $[0, 255]$, exit with 255.
- Otherwise, exit with the exit status of the last command in the pipeline (usually 0, but not always).
- When code is not a number, print `exit: CODE: invalid integer`.
- When more than one argument is passed, print `exit: too many arguments`.
- When job table is not empty, print `There are still jobs active.`
- Return `exit: There are still running jobs` if there are still active background jobs.
