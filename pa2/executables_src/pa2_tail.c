/**
 *
 * Fall 2026
 * SWE2024 System Programming Lab
 *
 * pa2_tail.c
 *
 * Basic implementation of the `tail` command
 * for the PA2 project.
 *
 */

#include "base.h"

const char *const BINARY_NAME = "pa2_tail";

// We use circular queue here to save the last N lines of the file.
// We can use lseek to seek from the EOF, but then we cannot handle pipes and stdin.

/////////////////////////////////////////////
//           Data Structure
/////////////////////////////////////////////

// Node structure for the queue
typedef struct {
    char *line;
    size_t length;
} Node;

// Circular queue to store the last N lines
typedef struct {
    size_t capacity; // Max number of lines to store
    size_t front;
    size_t rear;
    Node *nodes; // Array of nodes
    // We do not need to keep size, as we can calculate it
} Queue;

/// @brief Initialize a circular queue
/// @param capacity number of lines + 1
/// @return pointer to the initialized queue
[[nodiscard]] Queue *init_queue(size_t capacity);

/// @brief Destroy a circular queue
/// @param q pointer to the queue to destroy
[[gnu::nonnull]] void destroy_queue(Queue *q);

/// @brief Check if the queue is full
/// @param q pointer to the queue
/// @return `true` if full, `false` otherwise
[[gnu::nonnull]] bool is_full(Queue *q);

/// @brief Add a line to the circular queue
/// @param q pointer to the queue
/// @param line line to add
[[gnu::nonnull]] void enqueue(Queue *restrict q, const char *restrict line);

// There's no dequeue function, as we will overwrite the oldest line

/// @brief Flush the contents of the queue to stdout
/// @param q pointer to the queue
/// @note After flushing, `destroy_queue` should be called
[[gnu::nonnull]] void flush(Queue *q);

/////////////////////////////////////////////
//           tail Implementation
/////////////////////////////////////////////

/// @brief Parse the command-line arguments
/// @param argc arguments count
/// @param argv arguments vector
/// @param lines lines to read
/// @param filename filename to read from (nullptr for stdin)
/// @return `true` if parsing was successful, `false` otherwise.
bool parse_args(int argc, char *argv[static 1], long *restrict lines, char **restrict filename);

/// @brief Open the file and calls `read_fd` to read its contents.
/// @param filename filename to read (Not nullptr)
/// @param lines lines to read
/// @return `true` if processing was successful, `false` otherwise.
[[gnu::nonnull]] bool process_file(const char *filename, long lines);

/// @brief Read the contents from a file descriptor and prints to stdout
/// @param fd file descriptor to read from
/// @param filename filename to read from (nullptr for stdin)
/// @param lines lines to read
/// @return `true` if reading was successful, `false` otherwise.
[[gnu::nonnull]] bool read_fd(int fd, const char *filename, long lines);

/////////////////////////////////////////////
//          The main function
/////////////////////////////////////////////

int main(int argc, char *argv[]) {
    bool result = true;
    long lines = 10; // Default number of lines to print
    char *filename = nullptr;

    if (!parse_args(argc, argv, &lines, &filename)) {
        return EXIT_FAILURE;
    }

    if (filename == nullptr)
        result = read_fd(STDIN_FILENO, STR_STDIN, lines);
    else
        result = process_file(filename, lines);

    return by_ret(result);
}

/////////////////////////////////////////////
// Data Structure Implementation
/////////////////////////////////////////////

[[nodiscard]] Queue *init_queue(size_t capacity) {
    Queue *q = (Queue *)malloc(sizeof(Queue));
    if (q == nullptr)
        return nullptr;

    *q = (Queue){
        .capacity = capacity,
        .front = 0,
        .rear = 0,
        .nodes = (Node *)calloc(capacity, sizeof(Node)),
    };
    if (q->nodes == nullptr) {
        free(q);
        return nullptr;
    }

    return q;
}

[[gnu::nonnull]] void destroy_queue(Queue *q) {
    for (size_t i = 0; i < q->capacity; ++i) {
        free(q->nodes[i].line);
        q->nodes[i].line = nullptr;
    }
    free(q->nodes);
    q->nodes = nullptr;

    free(q);
    q = nullptr;
}

[[gnu::nonnull]] bool is_full(Queue *q) {
    return (q->rear + 1) % (q->capacity) == q->front;
}

[[gnu::nonnull]] void enqueue(Queue *restrict q, const char *restrict line) {
    // If queue is full, overwrite the oldest line
    if (is_full(q)) {
        free(q->nodes[q->front].line);
        q->nodes[q->front] = (Node){
            .line = nullptr,
            .length = 0,
        };
        q->front = (q->front + 1) % q->capacity;
    }

    q->nodes[q->rear] = (Node){
        .line = strdup(line),
        .length = strlen(line),
    };
    q->rear = (q->rear + 1) % q->capacity;
}

[[gnu::nonnull]] void flush(Queue *q) {
    for (size_t i = q->front; i != q->rear; i = (i + 1) % q->capacity) {
        if (q->nodes[i].line) {
            fputs(q->nodes[i].line, stdout);
        }
    }
}

/////////////////////////////////////////////
//        tail Implementation
/////////////////////////////////////////////

bool parse_args(int argc, char *argv[static 1], long *restrict lines, char **restrict filename) {
    // Parse command-line options
    int opt;
    opterr = 0; // Prevent getopt from printing errors

    while ((opt = getopt(argc, argv, ":n:")) != -1) {
        switch (opt) {
        case 'n':
            char *endptr;
            errno = 0;
            long val = strtol(optarg, &endptr, 10);

            // invalid number
            if (*optarg == '\0' || *endptr != '\0' || val < 0 || errno == ERANGE) {
                // Error case 3: Invalid number of lines
                fprintf(stderr, "%s: invalid number of lines: '%s'\n", BINARY_NAME, optarg);
                return false;
            }
            *lines = val;
            break;
        case ':':
            fprintf(stderr, "%s: option requires an argument -- '%c'\n", BINARY_NAME, optopt);
            return false;
        case '?':
        default:
            fprintf(stderr, "%s: invalid option -- '%c'\n", BINARY_NAME, optopt);
            return false;
        }
    }

    // Check for filename
    if (optind < argc) {
        *filename = argv[optind];
        if (strcmp(*filename, "-") == 0)
            *filename = nullptr; // Treat "-" as stdin
    }
    else {
        *filename = nullptr; // No filename provided, read from stdin
    }

    return true;
}

[[gnu::nonnull]] bool process_file(const char *filename, long lines) {
    int fd = open(filename, O_RDONLY);
    if (fd < 0) {
        // Error case 1: No such file or directory
        fprintf(stderr, "%s: cannot open '%s' for reading: %s\n", BINARY_NAME, filename, strerror(errno));
        return false;
    }

    // We don't need to close(fd), as read_fd will handle it
    return read_fd(fd, filename, lines);
}

[[gnu::nonnull]] bool read_fd(int fd, const char *filename, long lines) {
    if (lines <= 0) {
        return true; // No lines to read, return success
    }

    FILE *fp = (fd == STDIN_FILENO) ? stdin : fdopen(fd, "r");
    if (!fp) {
        perror(BINARY_NAME);
        return false;
    }

    Queue *q = init_queue((size_t)lines + 1);
    char *line = nullptr;
    size_t len = 0;
    ssize_t nread;

    if (q == nullptr) {
        fprintf(stderr, "%s: Cannot allocate memory\n", BINARY_NAME);
        if (fp != stdin)
            fclose(fp);
        return false;
    }

    while ((nread = getline(&line, &len, fp)) != -1) {
        enqueue(q, line);
    }
    free(line); // When using getline, free only once after the loop
    line = nullptr;

    if (ferror(fp)) {
        // Error case 2: File is a directory
        fprintf(stderr, "%s: error reading '%s': %s\n", BINARY_NAME, filename, strerror(errno));
        destroy_queue(q);

        if (fp != stdin)
            fclose(fp);
        return false;
    }

    flush(q);
    destroy_queue(q);
    if (fp != stdin)
        fclose(fp);

    return true;
}
