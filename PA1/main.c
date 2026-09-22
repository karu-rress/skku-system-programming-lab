#include "library.h"
#include "str.h"

int main(int argc, char *argv[]) {
    if (argc < 2) {
        const char *err_msg = "Please enter filename!\n";
        write(STDERR_FILENO, err_msg, slen(err_msg));
        return 1;
    }

    return 0;
}