/**
 *
 * 2026-Fall Semester
 * SWE2024 System Programming Lab
 *
 * main.c
 *
 * The main file for the PA1 project.
 *
 */

#include "io.h"
#include "str.h"

#define MAX_INPUT_SIZE STDIN_BUFFER_SIZE
#define LOG(x) println((x))

// search mode
enum Mode {
    SINGLE_WORD,
    MULTIPLE_WORDS,
    PHRASE,
    WILDCARD,
    EXIT = -1,
};

/// @brief Get the mode of the input string.
/// @param input The input string.
/// @return The mode of the input string.
enum Mode get_mode(const char *input);

// Search for a single word
void search_single_word(const char *filename, const char *query);

// Search for multiple words
void search_multiple_words(const char *filename, const char *query);

// Search for a "phrase"
void search_phrase(const char *filename, const char *query);

// Search for a wild*card
void search_wildcard(const char *filename, const char *query);

// File buffer to hold a line
static char line_buf[FILE_BUF_SIZE + 1];

int main(int argc, char *argv[]) {
    if (argc < 2) {
        printerr("Please enter filename!\n");
        return 1;
    }

    // As the size of input file is unlimited,
    // we need to read the input file line by line.
    char buffer[MAX_INPUT_SIZE + 1] = "";
    while (true) {
        ssize_t len = scanln(buffer, MAX_INPUT_SIZE);
        // if EOF or error, break
        if (len < 0)
            break;

        enum Mode mode = get_mode(buffer);
        if (mode == EXIT)
            break;

        switch (mode) {
        case SINGLE_WORD:
            search_single_word(argv[1], buffer);
            break;
        case MULTIPLE_WORDS:
            search_multiple_words(argv[1], buffer);
            break;
        case PHRASE:
            search_phrase(argv[1], buffer);
            break;
        case WILDCARD:
            search_wildcard(argv[1], buffer);
            break;
        default:
            break;
        }
    }
    return 0;
}

enum Mode get_mode(const char *input) {
    if (scmp(input, "PA1EXIT") == 0)
        return EXIT;
    if (schr(input, '*') != NULL)
        return WILDCARD;
    if (schr(input, '"') != NULL)
        return PHRASE;

    return (count_words(input) == 1) ? SINGLE_WORD : MULTIPLE_WORDS;
}

void search_single_word(const char *filename, const char *query) {
    size_t word_len = 0;
    const char *word = extract_word(query, &word_len);

    // open the input file
    int fd = open(filename, O_RDONLY);
    if (fd < 0) {
        printerr("Error opening input file\n");
        return;
    }

    if (word_len == 0) {
        println("");
        close(fd);
        return;
    }

    FileReader fr;
    finit(&fr, fd);

    size_t line_no = 1;
    ssize_t line_len = 0;

    while ((line_len = fscanln(&fr, line_buf, sizeof(line_buf))) >= 0) {
        if ((size_t)line_len < word_len) {
            line_no++;
            continue;
        }

        size_t i = 0;

        while (line_buf[i] != '\0') {
            while (line_buf[i] != '\0' && is_space(line_buf[i]))
                i++;

            // fscanln converts '\n' to '\0'
            if (line_buf[i] == '\0')
                break;

            size_t start_idx = i;
            if ((size_t)line_len - start_idx < word_len)
                break;

            while (line_buf[i] != '\0' && !is_space(line_buf[i]))
                i++;

            if (i - start_idx == word_len && sncasecmp(line_buf + start_idx, word, word_len) == 0) {
                buf_putsz(line_no);
                buf_putchar(':');
                buf_putsz(start_idx);
                buf_putchar(' ');
            }
        }
        line_no++;
    }
    close(fd);

    buf_putchar('\n');
    buf_flush();
}

void search_multiple_words(const char *filename, const char *query) {
    const char *words[MAX_WORDS];
    size_t word_lens[MAX_WORDS];

    int num_words = extract_words(query, words, word_lens);
    int fd = open(filename, O_RDONLY);

    if (fd < 0) {
        printerr("Error opening input file\n");
        return;
    }

    if (num_words == 0) {
        println("");
        close(fd);
        return;
    }

    FileReader fr;
    finit(&fr, fd);

    size_t line_no = 1;
    ssize_t line_len = 0;

    while ((line_len = fscanln(&fr, line_buf, sizeof(line_buf))) >= 0) {
        bool matched_flags[MAX_WORDS] = { false };
        int mathced_count = 0;

        size_t i = 0;

        while (line_buf[i] != '\0') {
            while (line_buf[i] != '\0' && is_space(line_buf[i]))
                i++;

            if (line_buf[i] == '\0')
                break;

            size_t start_idx = i;
            while (line_buf[i] != '\0' && !is_space(line_buf[i]))
                i++;

            size_t word_len = i - start_idx;

            for (int w = 0; w < num_words; w++) {
                if (!matched_flags[w] && word_len == word_lens[w] && sncasecmp(line_buf + start_idx, words[w], word_lens[w]) == 0) {
                    matched_flags[w] = true;
                    mathced_count++;
                    break;
                }
            }

            if (mathced_count == num_words) {
                buf_putsz(line_no);
                buf_putchar(' ');
                break;
            }
        }
        line_no++;
    }
    close(fd);

    buf_putchar('\n');
    buf_flush();
}

void search_phrase(const char *filename, const char *query) {
    size_t phrase_len = 0;
    const char *phrase = extract_phrase(query, &phrase_len);

    int fd = open(filename, O_RDONLY);
    if (fd < 0) {
        printerr("Error opening input file\n");
        return;
    }

    if (phrase_len == 0) {
        println("");
        close(fd);
        return;
    }

    FileReader fr;
    finit(&fr, fd);

    size_t line_no = 1;
    ssize_t line_len = 0;

    while ((line_len = fscanln(&fr, line_buf, sizeof(line_buf))) >= 0) {
        if ((size_t)line_len < phrase_len) {
            line_no++;
            continue;
        }

        size_t max_i = (size_t)line_len - phrase_len;
        for (size_t i = 0; i <= max_i; i++) {
            if (i > 0 && !is_space(line_buf[i - 1]))
                continue;

            char next_c = line_buf[i + phrase_len];
            if (next_c != '\0' && !is_space(next_c))
                continue;

            if (sncasecmp(line_buf + i, phrase, phrase_len) == 0) {
                buf_putsz(line_no);
                buf_putchar(':');
                buf_putsz(i);
                buf_putchar(' ');
            }
        }
        line_no++;
    }
    close(fd);

    buf_putchar('\n');
    buf_flush();
}

void search_wildcard(const char *filename, const char *query) {
    const char *word1 = NULL, *word2 = NULL;
    size_t len1 = 0, len2 = 0;

    if (!extract_wildcards(query, &word1, &len1, &word2, &len2)) {
        println("");
        return;
    }

    int fd = open(filename, O_RDONLY);
    if (fd < 0) {
        printerr("Error opening input file\n");
        return;
    }

    FileReader fr;
    finit(&fr, fd);

    size_t line_no = 1;
    ssize_t line_len = 0;
    size_t min_len = len1 + len2 + 1;

    while ((line_len = fscanln(&fr, line_buf, sizeof(line_buf))) >= 0) {
        if ((size_t)line_len < min_len) {
            line_no++;
            continue;
        }

        bool found1 = false;
        size_t i = 0;

        while (line_buf[i] != '\0') {
            while (line_buf[i] != '\0' && is_space(line_buf[i]))
                i++;

            if (line_buf[i] == '\0')
                break;

            size_t start_idx = i;
            while (line_buf[i] != '\0' && !is_space(line_buf[i]))
                i++;

            size_t word_len = i - start_idx;
            if (found1 && word_len == len2 && sncasecmp(line_buf + start_idx, word2, len2) == 0) {
                buf_putsz(line_no);
                buf_putchar(' ');
                break;
            }

            if (word_len == len1 && sncasecmp(line_buf + start_idx, word1, len1) == 0) {
                found1 = true;
            }
        }
        line_no++;
    }
    close(fd);

    buf_putchar('\n');
    buf_flush();
}
