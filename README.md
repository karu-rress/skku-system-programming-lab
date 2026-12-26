# [SKKU] System Programming Lab

This repository contains assignments for the **[SWE2024] System Programming Lab** course at Sungkyunkwan University in Fall 2026. The assignments covers UNIX/Linux system programming including basic Linux system calls, network programming, and concurrent programming.

The reference textbook for the course is **Computer Systems: A Programmer's Perspective, 3rd Edition** by Randal E. Bryant and David R. O'Hallaron.

## Course Information

| Field | Details |
|---|---|
| **Course Title** | **System Programming Lab**<br>시스템프로그래밍실습 |
| **Institution** | Sungkyunkwan University |
| **Department** | Dept. of Computer Science and Engineering |
| **Semester** | Fall 2026 |
| **Grade** | A+ |

## Assignments

| Assignment | Topic | Description |
|---|---|---|
| [PA1](./pa1/) | File I/O | Basic search operations on a text file |
| [PA2](./pa2/) | Shell | Create a shell with signal, redirection and pipe support |
| [PA3](./pa3/) | Concurrent Programming | Design and implement a reservation server that supports many clients |
| [Week 1](./week01/) | Coding in Linux | Compile and run C program in Linux |
| [Week 2](./week02/) | GCC / GDB | Debugging with GDB |
| [Week 3](./week03/) | Shell Script & Makefile & Git | Write shell scripts and makefiles for automating tasks |
| [Week 4](./week04/) | File I/O | Add line numbers to a text file using Unix File I/O |
| [Week 5](./week05/) | Processes | Make a simple mini shell |
| [Week 6](./week06/) | Signals | Implement queued signal |
| [Week 7](./week07/) | IPC | Make mini shell that supports I/O redirection & pipes |
| [Week 9](./week09/) | System V IPC | Make chatting program using message queues |
| [Week 10](./week10/) | Sockets | Make a file transfer service |
| [Week 11](./week11/) | Pthreads | Matrix-vector multiplication using multi-threading |
| [Week 12](./week12/) | Concurrent Programming | Make a chatting room using `poll()` |
| [Week 13](./week13/) | Synchronization | Make producer and consumer working at the same time |
| [Week 14](./week14/) | Daemon | Create a thread-safe echo daemon |

Each assignment directory contains its own source code and README with project-specific details and instructions.

## Requirements
- Linux (Tested environment: Arch Linux 64-bit, Ubuntu 24.04 LTS 64-bit)
- GCC 13 or higher, supporting C23 standard
- make
- valgrind
- vim
- libargon2-dev
- libbsd
- libedit

## Getting Started
1. Clone this repository.
2. Navigate to the directory of the assignment you want to explore.
3. `make` to compile the code.
4. Run the executable(s).

## Project Structure
```
.
├── pa1/
├── pa2/
├── pa3/
├── week01/
├── week02/
├── week03/
├── week04/
├── week05/
├── week06/
├── week07/
├── week09/
├── week10/
├── week11/
├── week12/
├── week13/
├── week14/
└── README.md
```
