#include "io.h"

// In case write() does not write all bytes,
// we need to ensure that all bytes are written.
// This function cannot be called from outside.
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
    if (err_msg) {
        write_all(STDERR_FILENO, err_msg, slen(err_msg));
    }
}

void print(const char *msg) {
    if (msg) {
        write_all(STDOUT_FILENO, msg, slen(msg));
    }
}

//-------------

static char in_buf[STDIN_BUFFER_SIZE];
static ssize_t in_buf_len = 0;
static ssize_t in_buf_pos = 0;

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