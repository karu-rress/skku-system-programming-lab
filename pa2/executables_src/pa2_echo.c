/**
 *
 * Fall 2026
 * SWE2024 System Programming Lab
 *
 * pa2_echo.c
 *
 * Basic implementation of the `echo` command
 * for the PA2 project.
 *
 */

#include "base.h"

const char *const BINARY_NAME = "pa2_echo";

/// @brief Converts a character to its corresponding escape character
/// @param c The character to convert
/// @return Other than n, t, and \, returns the character itself. Otherwise, returns the corresponding escape character.
[[nodiscard]] char to_escape_char(char c);

/// @brief Writes the contents of the buffer to STDOUT if the buffer is full
/// @param buffer The buffer to write
/// @param buffer_i The current index in the buffer
[[gnu::nonnull]] void write_when_needed(char *buffer, size_t *buffer_i);

/// @brief Handles command-line options for the `echo` command
/// @param argc The number of command-line arguments
/// @param argv The array of command-line arguments
/// @param print_newline Set to true if the -n option is not provided, false otherwise
/// @param enable_escape Set to true if the -e option is provided, false otherwise
/// @return The index of the first non-option argument
[[gnu::nonnull]] int parse_args(int argc, char *argv[static 1], bool *print_newline, bool *enable_escape);

int main(int argc, char *argv[]) {
    bool print_newline = true;
    bool enable_escape = false;
    int i = parse_args(argc, argv, &print_newline, &enable_escape);

    char buffer[BUFFER_SIZE];
    size_t buffer_i = 0;

    for (; i < argc; i++) {
        for (size_t j = 0; argv[i][j] != '\0'; j++) {
            write_when_needed(buffer, &buffer_i);
            if (enable_escape && argv[i][j] == '\\' && argv[i][j + 1] != '\0')
                buffer[buffer_i++] = to_escape_char(argv[i][++j]);

            else
                buffer[buffer_i++] = argv[i][j];
        }
        if (i < argc - 1) {
            write_when_needed(buffer, &buffer_i);
            buffer[buffer_i++] = ' ';
        }
    }

    if (buffer_i > 0)
        write(STDOUT_FILENO, buffer, buffer_i);

    if (print_newline)
        write(STDOUT_FILENO, "\n", 1);

    return 0;
}

[[nodiscard]] char to_escape_char(char c) {
    switch (c) {
    case 'n':
        return '\n';
    case 't':
        return '\t';
    case '\\':
        return '\\';
    default:
        return c;
    }
}

[[gnu::nonnull]] void write_when_needed(char *buffer, size_t *buffer_i) {
    if (*buffer_i >= BUFFER_SIZE - 1) {
        write(STDOUT_FILENO, buffer, *buffer_i);
        *buffer_i = 0;
    }
}

[[gnu::nonnull]] int parse_args(int argc, char *argv[static 1], bool *print_newline, bool *enable_escape) {
    opterr = 0; // prevent printing opt errors.

    int opt;
    while ((opt = getopt(argc, argv, "+neEh")) != -1) {
        switch (opt) {
        case 'n':
            *print_newline = false;
            break;
        case 'e':
            *enable_escape = true;
            break;
        case 'E':
            *enable_escape = false;
            break;
        case 'h':
            printf("Usage: %s [OPTION]... [STRING]...\n", argv[0]);
            printf("Echo the STRING(s) to standard output.\n");
            printf(" -n   do not output the trailing newline\n");
            printf(" -e   enable interpretation of backslash escapes\n");
            printf(" -E   disable interpretation of backslash escapes (default)\n");
            printf(" -h   display this help and exit\n");
            exit(EXIT_SUCCESS);
        case '?':
            return optind - 1; // treat unknown option as a non-option argument
        }
    }
    return optind; // optind is the index of the first non-option argument
}
