/**
 *
 * 2026-Fall Semester
 * SWE2024 System Programming Lab
 *
 * pa2_cat.c
 *
 * Basic implementation of the `cat` command
 * for the PA2 project.
 *
 */

#include "base.h"
#define BINARY_NAME "pa2_cat"

/// @brief Open a file and calls `read_fd` to read its contents.
/// @param filename Name of the file to open and read.
/// @return true if successful, false otherwise.
[[gnu::nonnull(1)]] bool process_file(const char *filename);

/// @brief Read the contents of a file descriptor and prints to stdout.
/// @param fd File descriptor to read from.
/// @param filename Name of the file being read.
/// @return true if successful, false otherwise.
[[gnu::nonnull(2)]] bool read_fd(int fd, const char *filename);

int main(int argc, char *argv[]) {
    if (argc == 1) { // No files provided, read from stdin
        return by_ret(read_fd(STDIN_FILENO, STR_STDIN));
    }

    bool result = true;
    for (int i = 1; i < argc; ++i) {
        if (!process_file(argv[i]))
            result = false;
    }

    return by_ret(result);
}

[[gnu::nonnull(1)]] bool process_file(const char *filename) {
    // Check for stdin
    if (strcmp(filename, "-") == 0) {
        return read_fd(STDIN_FILENO, STR_STDIN);
    }

    int fd = open(filename, O_RDONLY);
    if (fd < 0) {
        // Error case 1: File does not exist
        // Error case 3: Permission denied
        fprintf(stderr, "%s: %s: %s\n", BINARY_NAME, filename, strerror(errno));
        return false;
    }

    bool success = read_fd(fd, filename);
    close(fd);
    return success;
}

[[gnu::nonnull(2)]] bool read_fd(int fd, const char *filename) {
    static char buf[BUFFER_SIZE];
    ssize_t b_read;

    while ((b_read = read(fd, buf, sizeof buf)) > 0) {
        if (!write_all(STDOUT_FILENO, buf, (size_t)b_read)) {
            fprintf(stderr, "%s: %s\n", BINARY_NAME, strerror(errno));
            return false;
        }
    }

    if (b_read < 0) {
        // Error case 2: File is a directory
        fprintf(stderr, "%s: %s: %s\n", BINARY_NAME, filename, strerror(errno));
        return false;
    }

    return true;
}
