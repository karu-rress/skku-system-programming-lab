/**
 *
 * 2026-Fall Semester
 * SWE2024 System Programming Lab
 *
 * pa2_mv.c
 *
 * Basic implementation of the `mv` command
 * for the PA2 project.
 *
 */

#include "base.h"
#define BINARY_NAME "pa2_mv"

/**
# Synopsis
`pa2_mv SOURCE DEST`
`pa2_mv SOURCE… DIRECTORY`

# Description
- Rename SOURCE to DEST.
- If DEST exists and it is a file, overwrite DEST completely.
- When handling errors, print just the basename ( ‘foo.txt’ instead of ‘/…/…/foo.txt’ or ‘bar/foo.txt’)
- TARGET: DEST or DIRECTORY/basename(SOURCE)

**/

/// @brief Parse command-line arguments for the `mv` command.
/// @param argc argument count
/// @param argv argument vector
/// @param sources array of source file paths
/// @param count number of source files
/// @param dest destination file or directory
/// @param dest_is_dir flag indicating if the destination is a directory
/// @return `true` if parsing was successful, `false` otherwise.
bool parse_args(int argc, char *argv[static 1], char ***sources, int *count, char **dest, bool *dest_is_dir);

/// @brief Move a file (or directory) from source to destination.
/// @param src source file path
/// @param dst destination file path
/// @return `true` if the move was successful, `false` otherwise.
bool move_file(const char *src, const char *dst);

int main(int argc, char *argv[]) {
    char **sources = nullptr;
    char *dest = nullptr;
    bool dest_is_dir = false;
    int count;

    if (!parse_args(argc, argv, &sources, &count, &dest, &dest_is_dir)) {
        return EXIT_FAILURE;
    }

    bool result = true;
    static char dest_path[BUFFER_SIZE];

    for (int i = 0; i < count; i++) {
        if (dest_is_dir) { // If DEST is a directory, path: DEST/basename(SOURCE)
            snprintf(dest_path,
                sizeof dest_path,
                (dest[strlen(dest) - 1] == '/') ? "%s%s" : "%s/%s",
                dest, pa2_basename(sources[i]));
        }

        if (!move_file(sources[i], dest_is_dir ? dest_path : dest)) {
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
            fprintf(stderr, "%s: missing destination file operand after '%s'\n", BINARY_NAME, pa2_basename(argv[1]));

        return false;
    }

    *dest = argv[argc - 1];
    struct stat dest_stat;
    bool dest_exists = (stat(*dest, &dest_stat) == 0) || (errno == ENOTDIR); // check if dest exists
    *dest_is_dir = dest_exists && S_ISDIR(dest_stat.st_mode); // check
    size_t dest_len = strlen(*dest);
    bool dest_ends_with_slash = (dest_len > 0 && (*dest)[dest_len - 1] == '/');

    // dest must be a directory but not a directory
    if ((dest_ends_with_slash || argc > 3) && !*dest_is_dir) {
        errno = ENOTDIR; // Set errno to Not a directory

        if (dest_exists) // Error case 5: Target directory is not a directory
            fprintf(stderr, "%s: cannot stat '%s': %s\n", BINARY_NAME, *dest, strerror(errno));
        else // Error case 4: Target directory does not exist
            fprintf(stderr, "%s: cannot move '%s' to '%s': %s\n",
                BINARY_NAME, pa2_basename(argv[1]), *dest, strerror(errno));

        return false;
    }

    *sources = &argv[1];
    *count = argc - 2;

    return true;
}

bool move_file(const char *src, const char *dst) {
    struct stat src_stat;
    struct stat dst_stat;

    if (lstat(src, &src_stat) < 0) { // Error case 3: Source file does not exist
        fprintf(stderr, "%s: cannot stat '%s': %s\n",
            BINARY_NAME, pa2_basename(src), strerror(errno));
        return false;
    }

    bool dst_exists = (lstat(dst, &dst_stat) == 0);
    bool same_file = dst_exists && (src_stat.st_ino == dst_stat.st_ino) && (src_stat.st_dev == dst_stat.st_dev);
    if (strcmp(src, dst) == 0 || same_file) { // Error case 7: SOURCE and TARGET are the same
        fprintf(stderr, "%s: '%s' and '%s' are the same file\n",
            BINARY_NAME, pa2_basename(src), dst);
        return false;
    }

    if (S_ISDIR(src_stat.st_mode)) {
        char parent_buf[BUFFER_SIZE];
        snprintf(parent_buf, sizeof parent_buf, "%s", dst);
        char *last_slash = strrchr(parent_buf, '/');
        if (last_slash) {
            if (last_slash == parent_buf)
                *(last_slash + 1) = '\0'; // Keep the leading slash for root directory

            else
                *last_slash = '\0'; // Remove the last component to get the parent directory
        }
        else {
            snprintf(parent_buf, sizeof parent_buf, ".");
        }

        char real_src[BUFFER_SIZE];
        char real_parent[BUFFER_SIZE];

        realpath(src, real_src);
        realpath(parent_buf, real_parent);

        if (realpath(src, real_src) != nullptr && realpath(parent_buf, real_parent) != nullptr) {
            size_t len_src = strlen(real_src);
            if (strncmp(real_parent, real_src, len_src) == 0 && (real_parent[len_src] == '/' || real_parent[len_src] == '\0')) {
                // Error case 8: DIRECTORY is a subdirectory of SOURCE
                fprintf(stderr, "%s: cannot move '%s' to a subdirectory of itself, '%s'\n",
                    BINARY_NAME, pa2_basename(src), dst);
                return false;
            }
        }

        if (!S_ISDIR(dst_stat.st_mode) && dst_exists) { // Not a specified error, but handle it
            // The error should be "BINARY_NAME: strerror(errno)",
            // but following the coreutils behavior.
            fprintf(stderr, "%s: cannot overwrite non-directory '%s' with directory '%s'\n",
                BINARY_NAME, pa2_basename(dst), pa2_basename(src));
            return false;
        }
    }

    if (rename(src, dst) == 0)
        return true;

    // Failed to rename, handle errors
    if (errno == EACCES || errno == EPERM) { // Error case 6: Permission denied
        fprintf(stderr, "%s: cannot move '%s' to '%s': Permission denied\n",
            BINARY_NAME, pa2_basename(src), dst);
    }
    else {
        fprintf(stderr, "%s: %s\n", BINARY_NAME, strerror(errno));
    }
    return false;
}
