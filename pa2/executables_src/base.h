/**
 *
 * Fall 2026
 * SWE2024 System Programming Lab
 *
 * base.h
 *
 * Base header files and functions
 * for PA2 executables.
 *
 */

#ifndef _PA2_BASE_H_
#define _PA2_BASE_H_

// Library headers
#include <ctype.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

// Constants
enum { BUFFER_SIZE = 8192 };

#define STR_STDIN "standard input"

// Macro or inline functions
#define value_or(val, alt) _Generic((val), \
    int: (val),                            \
    long: (val),                           \
    long long: (val),                      \
    unsigned int: (val),                   \
    unsigned long: (val),                  \
    unsigned long long: (val),             \
    float: (val),                          \
    double: (val),                         \
    long double: (val),                    \
    char: (val),                           \
    unsigned char: (val),                  \
    void *: ((val) ? (val) : (alt)),       \
    char *: ((val) ? (val) : (alt)),       \
    const char *: ((val) ? (val) : (alt)), \
    default: (alt))

// if ret is true, then EXIT_SUCCESS, else EXIT_FAILURE
#define by_ret(ret) ((ret) ? EXIT_SUCCESS : EXIT_FAILURE)

/// @brief Write the entire string to the given file descriptor.
/// @param fd File descriptor to write to.
/// @param str String to write.
/// @param len Length of the string to write.
/// @return true if the entire string was written, false otherwise.
static inline bool write_all(int fd, const char *str, size_t len) {
    size_t total_written = 0;
    while (total_written < len) {
        ssize_t written = write(fd, str + total_written, len - total_written);
        if (written < 0)
            return false;
        total_written += (size_t)written;
    }
    return true;
}

/// @brief Get the name of the file without directory
/// @param path Path to the file
/// @return Pointer to the basename of the file
static inline const char *pa2_basename(const char *path) {
    const char *path_p = strrchr(path, '/');
    return path_p ? path_p + 1 : path;
}

#endif
