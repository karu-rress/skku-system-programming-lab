# Week 11: Pthreads

**Matrix-vector multiplication using multi-threading**
- Product of $M \times N$ matrix and $N \times 1$ vector is $M \times 1$ vector.
- Row size ($M$) and column size ($N$) of matrix are given as command-line arguments.
- Elements of matrix and vector are randomly generated (data type is `uint64_t`).
  - Reduce range to 0~9 with modular reduction (%) by using multiple threads.
  - `thread_mod_reduc_datastruct` is used to read the array pointer and size.
- Matrix-vector multiplication is done with multiple threads.
  - Each thread performs a dot product between a row and the vector.
  - `thread_mvm_datastruct` is used to read the vector, matrix row, and column size ($N$) and store calculation result (`uint64_t`).
- Main function must wait for all threads to terminate before terminating.
- The multi-threaded operations are done in batches of $c$ threads, where $c$ is the number of cores in the system.
- Provided `Makefile` compiles the program into two executables: `w11` and `w11_debug`
- `w11_debug` checks if the result matches with the result from the single-threaded function.
- `make test` checks if there are memory issues with the program.
