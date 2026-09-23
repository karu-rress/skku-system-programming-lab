#include "io.h"
#include "str.h"

#define MAX_INPUT_SIZE STDIN_BUFFER_SIZE

int main(int argc, char *argv[]) {
    if (argc < 2) {
        printerr("Please enter filename!\n");
        return 1;
    }

    // open the input file
    const char *filename = argv[1];
    int fd = open(filename, O_RDONLY);
    if (fd < 0) {
        printerr("Error opening input file\n");
        return 2;
    }

    char buffer[MAX_INPUT_SIZE + 1] = "";
    while (1) {
        ssize_t len = scanln(buffer, MAX_INPUT_SIZE);
        // if EOF or error, break
        if (len < 0)
            break;
        
        // if PA1EXIT has given, also break
        if (scmp(buffer, "PA1EXIT") == 0)
            break;


    }

    int ret = close(fd);
    if (ret < 0) {
        printerr("Error closing input file\n");
        return 3;
    }

    return 0;
}