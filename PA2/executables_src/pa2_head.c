/**
 *
 * 2026-Fall Semester
 * SWE2024 System Programming Lab
 *
 * pa2_head.c
 *
 * Basic implementation of the `head` command
 * for the PA2 project.
 *
 */

#include "base.h"
#define BINARY_NAME "pa2_head"

/// @brief Parse the command-line arguments
/// @param argc arguments count
/// @param argv arguments vector
/// @param lines lines to read
/// @param filename filename to read from (nullptr for stdin)
/// @return `true` if parsing was successful, `false` otherwise.
bool parse_args(int argc, char *argv[static 1], long *restrict lines, char **restrict filename);

/// @brief Open the file and calls `read_fd` to read its contents.
/// @param filename filename to read (Not nullptr)
/// @param lines lines to read
/// @return `true` if processing was successful, `false` otherwise.
[[gnu::nonnull]] bool process_file(const char *filename, long lines);

/// @brief Read the contents from a file descriptor and prints to stdout
/// @param fd file descriptor to read from
/// @param filename filename to read from
/// @param lines lines to read
/// @return `true` if reading was successful, `false` otherwise.
[[gnu::nonnull]] bool read_fd(int fd, const char *filename, long lines);

int main(int argc, char *argv[]) {
    bool result = true;
    long lines = 10; // Default number of lines to print
    char *filename = nullptr;

    if (!parse_args(argc, argv, &lines, &filename)) {
        return EXIT_FAILURE;
    }

    if (filename == nullptr)
        result = read_fd(STDIN_FILENO, STR_STDIN, lines);
    else
        result = process_file(filename, lines);

    return by_ret(result);
}

bool parse_args(int argc, char *argv[static 1], long *restrict lines, char **restrict filename) {
    int opt;
    opterr = 0; // Prevent getopt from printing errors automatically

    while ((opt = getopt(argc, argv, ":n:")) != -1) {
        switch (opt) {
        case 'n':
            char *endptr;
            errno = 0;
            long val = strtol(optarg, &endptr, 10);

            // invalid number
            if (*optarg == '\0' || *endptr != '\0' || val < 0 || errno == ERANGE) {
                // Error case 3: Invalid number of lines
                fprintf(stderr, "%s: invalid number of lines: '%s'\n", BINARY_NAME, optarg);
                return false;
            }
            *lines = val;
            break;
        case ':':
            fprintf(stderr, "%s: option requires an argument -- '%c'\n", BINARY_NAME, optopt);
            return false;
        case '?':
        default:
            fprintf(stderr, "%s: invalid option -- '%c'\n", BINARY_NAME, optopt);
            return false;
        }
    }

    // Check for filename
    if (optind < argc) {
        *filename = argv[optind];
        if (strcmp(*filename, "-") == 0)
            *filename = nullptr; // Treat "-" as stdin
    }
    else {
        *filename = nullptr; // No filename provided, read from stdin
    }

    return true;
}

[[gnu::nonnull]] bool process_file(const char *filename, long lines) {
    int fd = open(filename, O_RDONLY);
    if (fd < 0) {
        // Error case 1: No such file or directory
        fprintf(stderr, "%s: cannot open '%s' for reading: %s\n", BINARY_NAME, filename, strerror(errno));
        return false;
    }

    bool success = read_fd(fd, filename, lines);
    close(fd);
    return success;
}

[[gnu::nonnull]] bool read_fd(int fd, const char *filename, long lines) {
    static char buf[BUFFER_SIZE];
    ssize_t b_read;
    long cnt = 0; // Count of lines read

    if (lines <= 0) {
        return true; // No lines to read, return success
    }

    while ((b_read = read(fd, buf, sizeof buf)) > 0) {
        for (ssize_t i = 0; i < b_read; i++) {
            if (buf[i] == '\n') {
                cnt++; // Finished reading a line

                if (cnt >= lines) {
                    ssize_t to_write = i + 1; // Include the newline character
                    if (!write_all(STDOUT_FILENO, buf, (size_t)to_write)) {
                        fprintf(stderr, "%s: %s\n", BINARY_NAME, strerror(errno));
                        return false;
                    }
                    return true;
                }
            }
        }

        if (!write_all(STDOUT_FILENO, buf, (size_t)b_read)) {
            fprintf(stderr, "%s: %s\n", BINARY_NAME, strerror(errno));
            return false;
        }
    }

    if (b_read < 0) { // Error occurred during read
        // Error case 2: File is a directory
        fprintf(stderr, "%s: error reading '%s': %s\n",
            BINARY_NAME, filename, strerror(errno));
        return false;
    }

    return true;
}
