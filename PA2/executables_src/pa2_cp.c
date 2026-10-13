/**
 *
 * 2026-Fall Semester
 * SWE2024 System Programming Lab
 *
 * pa2_cp.c
 *
 * Basic implementation of the `cp` command
 * for the PA2 project.
 *
 */

#include "base.h"
#define BINARY_NAME "pa2_cp"

/// @brief Parse command-line arguments for the `cp` command.
/// @param argc argument count
/// @param argv argument vector
/// @param sources array of source file paths
/// @param count number of source files
/// @param dest destination file or directory
/// @param dest_is_dir flag indicating if the destination is a directory
/// @return `true` if parsing was successful, `false` otherwise.
bool parse_args(int argc, char *argv[static 1], char ***sources, int *count, char **dest, bool *dest_is_dir);

/// @brief Copy a file from source to destination.
/// @param src source file path
/// @param dst destination file path
/// @return `true` if the copy was successful, `false` otherwise.
bool copy_file(const char *src, const char *dst);

int main(int argc, char *argv[]) {
    char **sources = nullptr;
    char *dest = nullptr;
    bool dest_is_dir = false;
    int count;

    if (!parse_args(argc, argv, &sources, &count, &dest, &dest_is_dir)) {
        return EXIT_FAILURE;
    }

    static char dest_path[BUFFER_SIZE];
    if (count == 1) { // Only one source file
        if (dest_is_dir) {
            snprintf(dest_path,
                sizeof dest_path,
                (dest[strlen(dest) - 1] == '/') ? "%s%s" : "%s/%s",
                dest, pa2_basename(sources[0]));

            return by_ret(copy_file(sources[0], dest_path));
        }

        return by_ret(copy_file(sources[0], dest));
    }

    // Source files are more than one (dest must be a directory)
    bool result = true;
    for (int i = 0; i < count; i++) {
        snprintf(dest_path,
            sizeof dest_path,
            (dest[strlen(dest) - 1] == '/') ? "%s%s" : "%s/%s",
            dest, pa2_basename(sources[i]));

        if (!copy_file(sources[i], dest_path)) {
            result = false;
        }
    }

    return by_ret(result);
}

bool parse_args(int argc, char *argv[static 1], char ***sources, int *count, char **dest, bool *dest_is_dir) {
    if (argc < 3) {
        if (argc == 1) // Error case 1: No arguments are passed
            fprintf(stderr, "%s: missing file operand\n", BINARY_NAME);

        else // Error case 2: Only one argument is passed
            fprintf(stderr, "%s: missing destination file operand after '%s'\n", BINARY_NAME, argv[1]);

        return false;
    }

    *dest = argv[argc - 1];
    struct stat dest_stat;
    bool dest_exists = (stat(*dest, &dest_stat) == 0) || (errno == ENOTDIR); // check if dest exists
    *dest_is_dir = dest_exists && S_ISDIR(dest_stat.st_mode); // check if dest is directory
    size_t dest_len = strlen(*dest);
    bool dest_ends_with_slash = (dest_len > 0 && (*dest)[dest_len - 1] == '/');

    // dest must be a directory but not a directory
    if ((dest_ends_with_slash || argc > 3) && !*dest_is_dir) {
        errno = ENOTDIR; // Set errno to Not a directory

        if (dest_exists) // Error case 5: Target directory is not a directory
            fprintf(stderr, "%s: cannot stat '%s': %s\n", BINARY_NAME, *dest, strerror(errno));
        else // Error case 4: Target directory does not exist
            fprintf(stderr, "%s: cannot create regular file '%s': %s\n", BINARY_NAME, *dest, strerror(errno));
        return false;
    }

    *sources = &argv[1];
    *count = argc - 2;

    return true;
}

bool copy_file(const char *src, const char *dst) {
    struct stat src_stat;
    struct stat dst_stat;

    if (stat(src, &src_stat) < 0) { // Check if source file exists
        // Error case 3: Source file does not exist
        fprintf(stderr, "%s: cannot stat '%s': %s\n", BINARY_NAME, src, strerror(errno));
        return false;
    }

    bool dst_exists = (stat(dst, &dst_stat) == 0); // Check if destination file exists
    bool same_file = dst_exists && (src_stat.st_ino == dst_stat.st_ino) && (src_stat.st_dev == dst_stat.st_dev);

    if (strcmp(src, dst) == 0 || same_file) {
        // Error case 7: Source and target are the same
        fprintf(stderr, "%s: '%s' and '%s' are the same file\n", BINARY_NAME, src, dst);
        return false;
    }

    int src_fd = open(src, O_RDONLY);
    if (src_fd < 0) {
        // Not a specified error, but handle it
        fprintf(stderr, "%s: cannot open '%s' for reading: %s\n", BINARY_NAME, src, strerror(errno));
        return false;
    }

    mode_t mode = src_stat.st_mode & 0777; // Get the permission bits of the source file
    int dst_fd = open(dst, O_WRONLY | O_CREAT | O_TRUNC, mode);
    if (dst_fd < 0) {
        // Error case 6: Directory cannot be accessed
        fprintf(stderr, "%s: cannot create regular file '%s': %s\n", BINARY_NAME, dst, strerror(errno));
        close(src_fd);
        return false;
    }

    static char buf[BUFFER_SIZE];
    ssize_t bytes_read;
    bool success = true;

    while ((bytes_read = read(src_fd, buf, sizeof buf)) > 0) {
        if (!write_all(dst_fd, buf, (size_t)bytes_read)) {
            // Error occurred during write
            fprintf(stderr, "%s: %s\n", BINARY_NAME, strerror(errno));
            success = false;
            break;
        }
    }

    if (bytes_read < 0) { // Error occurred during read
        fprintf(stderr, "%s: %s\n", BINARY_NAME, strerror(errno));
        success = false;
    }

    close(src_fd);
    close(dst_fd);

    return success;
}
