/**
 *
 * Fall 2026
 * SWE2024 System Programming Lab
 *
 * pa2_rm.c
 *
 * Basic implementation of the `rm` command
 * for the PA2 project.
 *
 */

#include "base.h"

const char *const BINARY_NAME = "pa2_rm";

int main(int argc, char *argv[]) {
    if (argc < 2) { // Error case 1: No files provided
        fprintf(stderr, "%s: missing operand\n", BINARY_NAME);
        return EXIT_FAILURE;
    }

    bool result = true;
    for (int i = 1; i < argc; ++i) {
        if (unlink(argv[i]) < 0) { // failed to remove file
            // Error case 2: File does not exist
            // Error case 3: File is a directory
            fprintf(stderr, "%s: cannot remove '%s': %s\n", BINARY_NAME, argv[i], strerror(errno));
            result = false;
        }
    }

    return by_ret(result);
}
