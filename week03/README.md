# Week 3: Shell Script & Makefile & Git

## 1. Makefile

Write your own `Makefile` to compile the exercise. In your `Makefile`,
- Use at least one variable
- Use at least one automatic variable
- Make a `clean` rule which removes **only** the object files and the executable file you have created
- Make a rule that will create an executable called `w3`

## 2. Shell

Write a shell script for scoring your `plus` & `minus`
- Name the shell script as `score.sh`, which receives two input arguments (i.e., `./score.sh A B`) -> no need to error-check
- This sciprt follows the following process:
- 1. Compile your program using the `Makefile` created in Exercise 1
- 2. Use bash arithmetic to calculate the sum ($A + B$) and difference ($A - B$) and write those to `answer.txt`
- 3. Run the `w3` program with the inputs and write the output to `output.txt`
- Compare `answer.txt` and `output.txt` with `diff` command and store the output in result.txt
- Clean object files and executable file using the `Makefile`'s clean rule

