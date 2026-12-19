# Week 7: IPC

**Make mini shell that supports I/O redirection & pipes**
- Should be under an infinite loop with conditional exit
- Should execute the entered command on the child process
- Should make the parent process wait for all the child processes to finish before exiting
- Should execute programs in `$PATH`
- Should handle 3 redirections (`<`, `>`, `>>`) and pipe (`|`)
- There will be only one redirection/pipe in a line
