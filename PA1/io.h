/**
 *
 * 2026-Fall Semester
 * SWE2024 System Programming Lab
 *
 * io.h
 *
 * This file contains the basic I/O functions
 * for the PA1 project.
 *
 */

#ifndef _PA1_IO_H_
#define _PA1_IO_H_

#include "library.h"
#include "str.h"

#define STDIN_BUFFER_SIZE 4096
#define STDOUT_BUFFER_SIZE 8192

/// @brief Print an error message to stderr.
/// @param err_msg The error message to print.
void printerr(const char *err_msg);

/// @brief Print a message to stdout.
/// @param msg The message to print.
void print(const char *msg);

/// @brief Print a message to stdout followed by a newline.
/// @param msg The message to print.
void println(const char *msg);

// Low-level buffered output function
void buf_putchar(char c);
void buf_putstr(const char *str);
void buf_putsz(size_t num);
void buf_flush(void);


/// @brief Scan a line from stdin into the provided buffer.
/// @param buf The buffer to store the input.
/// @param max_len The maximum length of the buffer.
/// @return The number of characters read, or -1 on error.
ssize_t scanln(char *buf, size_t max_len);

////////////// FILE I/O //////////////
#define FILE_BUF_SIZE 65536

/// @brief A structure to hold file reading state.
typedef struct {
    int fd;
    char buf[FILE_BUF_SIZE];
    ssize_t len;
    ssize_t pos;
} FileReader;

/// @brief Initialize a FileReader.
/// @param fr A FileReader structure to initialize.
/// @param fd The file descriptor to read from.
inline static void finit(FileReader *fr, int fd) {
    fr->fd = fd;
    fr->len = 0;
    fr->pos = 0;
}

/// @brief Scan a line from a file into the provided buffer.
/// @param fr The FileReader to read from.
/// @param buf The buffer to store the input.
/// @param max_len The maximum length of the buffer.
/// @return The number of characters read, or -1 on error.
ssize_t fscanln(FileReader *fr, char *buf, size_t max_len);

#endif
