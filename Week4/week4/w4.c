// Hint for PA2: You can use this as the base code for cat, head, and tail

#include <fcntl.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <unistd.h>

enum { BATCH_SIZE = 4028 };

char do_not_touch_this_array[21];
char *to_string(uint64_t integer);
size_t w4_strlen(const char *str);
void get_output_filename(const char *input_filename, char *output_filename);

int main(int argc, const char *argv[]) {
    const char *input_filename = argv[1];
    if (input_filename == NULL) {
        const char *err_msg = "Please enter filename!\n";
        write(STDERR_FILENO, err_msg, w4_strlen(err_msg));
        return 1;
    }

    char output_filename[w4_strlen(input_filename) + 4];
    get_output_filename(input_filename, output_filename);

    uint64_t line_number = 1;

    // 1. Open the original file for reading
    int ifd = open(input_filename, O_RDONLY);
    if (ifd < 0) {
        const char *err_msg = "Error opening input file\n";
        write(STDERR_FILENO, err_msg, w4_strlen(err_msg));
        return 1;
    }

    // 2. Open the output file for writing
    int ofd = open(output_filename, O_WRONLY | O_CREAT, 0644);
    if (ofd < 0) {
        const char *err_msg = "Error opening output file\n";
        write(STDERR_FILENO, err_msg, w4_strlen(err_msg));
        return 1;
    }

    // 3. Read the input file
    char buf[BATCH_SIZE];
    ssize_t nread;
    int start_of_line = 1;

    while ((nread = read(ifd, buf, BATCH_SIZE)) > 0) {
        size_t buf_ptr = 0;

        // 4. Add line numbers
        for (size_t i = 0; i < nread; i++) {
            if (start_of_line) {
                const char *line_num = to_string(line_number);
                write(ofd, line_num, w4_strlen(line_num));
                write(ofd, " | ", 3);
                start_of_line = 0;
            }

            if (buf[i] == '\n') {
                write(ofd, buf + buf_ptr, i - buf_ptr + 1);
                line_number++;
                buf_ptr = i + 1;
                start_of_line = 1;
            }
        }

        if (buf_ptr < nread) {
            write(ofd, buf + buf_ptr, nread - buf_ptr);
        }
    }

    // 5. Close the files
    int ret;
    if ((ret = close(ifd)) < 0) {
        const char *err_msg = "Error closing input file\n";
        write(STDERR_FILENO, err_msg, w4_strlen(err_msg));
        return 3;
    }

    if ((ret = close(ofd)) < 0) {
        const char *err_msg = "Error closing output file\n";
        write(STDERR_FILENO, err_msg, w4_strlen(err_msg));
        return 3;
    }
}

// helper functions
char *to_string(uint64_t integer) {
    do_not_touch_this_array[20] = '\0';
    for (int i = 19; i >= 0; i--) {
        do_not_touch_this_array[i] = (integer % 10) + '0';
        integer /= 10;
        if (integer == 0)
            return (char *)&do_not_touch_this_array[i];
    }
    return (char *)do_not_touch_this_array;
}

size_t w4_strlen(const char *str) {
    int len;
    for (len = 0; str[len] != '\0'; len++)
        ;
    return len;
}

void get_output_filename(const char *input_filename, char *output_filename) {
    int len = w4_strlen(input_filename);
    int i;

    for (i = 0; i < len; i++) {
        output_filename[i] = input_filename[i];
    }

    output_filename[i++] = '.';
    output_filename[i++] = 'n';
    output_filename[i++] = 'o';
    output_filename[i] = '\0';
}
