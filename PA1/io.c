/**
 *
 * 2026-Fall Semester
 * SWE2024 System Programming Lab
 *
 * io.c
 *
 * This file contains the basic I/O functions
 * for the PA1 project.
 *
 */

#include "io.h"

//---------------- STDOUT/STDERR ----------------

/// @brief In case `write()` doesn't write all bytes, ensure that all bytes are written.
/// @param fd The file descriptor to write to.
/// @param str The string to write.
/// @param len The length of the string to write.
static void write_all(int fd, const char *str, size_t len) {
    size_t total_written = 0;
    while (total_written < len) {
        ssize_t written = write(fd, str + total_written, len - total_written);
        if (written <= 0) {
            break;
        }
        total_written += written;
    }
}

void printerr(const char *err_msg) {
    if (err_msg)
        write_all(STDERR_FILENO, err_msg, slen(err_msg));
}

void print(const char *msg) {
    if (msg)
        write_all(STDOUT_FILENO, msg, slen(msg));
}

void println(const char *msg) {
    buf_putstr(msg);
    buf_putchar('\n');
    buf_flush();
}

static char out_buf[STDOUT_BUFFER_SIZE];
static ssize_t out_buf_pos = 0;

void buf_putchar(char c) {
    if (out_buf_pos >= STDOUT_BUFFER_SIZE) {
        write_all(STDOUT_FILENO, out_buf, out_buf_pos);
        out_buf_pos = 0;
    }
    out_buf[out_buf_pos++] = c;
}

void buf_putstr(const char *str) {
    while (*str) {
        buf_putchar(*str++);
    }
}

void buf_putsz(size_t num) {
    char buffer[32]; // Enough to hold any size_t value
    int pos = 0;

    if (num == 0) {
        buf_putchar('0');
        return;
    }

    while (num > 0) {
        buffer[pos++] = (char)('0' + (num % 10));
        num /= 10;
    }

    // Reverse the string
    for (int i = pos - 1; i >= 0; i--) {
        buf_putchar(buffer[i]);
    }
}

void buf_flush(void) {
    if (out_buf_pos > 0) {
        write_all(STDOUT_FILENO, out_buf, out_buf_pos);
        out_buf_pos = 0;
    }
}

//---------------- STDIN ----------------

static char in_buf[STDIN_BUFFER_SIZE];
static ssize_t in_buf_len = 0;
static ssize_t in_buf_pos = 0;

/// @brief Get a character from the input buffer.
/// @param fd The file descriptor to read from.
/// @return The character read, or -1 on error.
static int get_char(int fd) {
    if (in_buf_pos >= in_buf_len) {
        in_buf_len = read(fd, in_buf, STDIN_BUFFER_SIZE);
        in_buf_pos = 0;

        if (in_buf_len <= 0) {
            return -1;
        }
    }
    return (unsigned char)in_buf[in_buf_pos++];
}

ssize_t scanln(char *out_buf, size_t max_len) {
    size_t pos = 0;

    while (pos < max_len) {
        int ch = get_char(STDIN_FILENO);
        if (ch == -1) {
            if (pos == 0)
                return -1;
            break;
        }
        if (ch == '\n')
            break;

        out_buf[pos++] = (char)ch;
    }

    out_buf[pos] = '\0';
    return (ssize_t)pos;
}

////////////// FILE I/O //////////////

/// @brief Get a character from a file.
/// @param fr The FileReader to read from.
/// @return The character read, or -1 on error.
static int fget_char(FileReader *fr) {
    if (fr->pos >= fr->len) {
        fr->len = read(fr->fd, fr->buf, FILE_BUF_SIZE);
        fr->pos = 0;

        if (fr->len <= 0) {
            return -1;
        }
    }
    return (unsigned char)fr->buf[fr->pos++];
}

ssize_t fscanln(FileReader *fr, char *buf, size_t max_len) {
    size_t pos = 0;
    while (pos < max_len - 1) {
        int ch = fget_char(fr);
        if (ch == -1) {
            if (pos == 0)
                return -1;
            break;
        }
        if (ch == '\n')
            break;

        buf[pos++] = (char)ch;
    }

    buf[pos] = '\0';
    return (ssize_t)pos;
}
