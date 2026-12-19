# Week 2: GCC / GDB

**Compilation:**  
```bash
gcc -o plus.o plus.c -ggdb -c -O0
gcc -o minus.o minus.c -ggdb -c -O0
gcc -o main.o main.c -ggdb -c -O0
gcc -o w2 plus.o, minus.o, main.o -O0
```

- Run your program with GDB.
- Enable logging once GDB starts.
    ```bash
    (gdb) set logging on
    ```
- Set the break points at `plus` and `minus` functions.
- Run the program with inputs 100 and 80.
- Show the return values of `plus` and `minus` by printing the values of the register `rax`.
- The return values should match the output of the program.
