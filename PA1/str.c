/**
 *
 * 2026-Fall Semester
 * SWE2024 System Programming Lab
 *
 * str.c
 *
 * This file contains the basic string functions
 * for the PA1 project.
 *
 */

#include "str.h"

size_t slen(const char *str) {
    const char *s = str;
    while (*s != '\0') {
        s++;
    }
    return (size_t)(s - str);
}

char *scpy(char *restrict dest, const char *restrict src) {
    char *ptr = dest;

    while ((*ptr++ = *src++) != '\0') { }

    return dest;
}

int scmp(const char *str1, const char *str2) {
    while (*str1 && (*str1 == *str2)) {
        str1++;
        str2++;
    }
    return *(const unsigned char *)str1 - *(const unsigned char *)str2;
}

int sncasecmp(const char *str1, const char *str2, size_t n) {
    if (n == 0) {
        return 0;
    }

    while (n-- > 0) {
        char c1 = to_lower(*str1);
        char c2 = to_lower(*str2);

        if (c1 != c2 || c1 == '\0' || c2 == '\0') {
            return (unsigned char)c1 - (unsigned char)c2;
        }
        str1++;
        str2++;
    }
    return 0;
}

char *scat(char *restrict dest, const char *restrict src) {
    char *ptr = dest;

    while (*ptr != '\0') {
        ptr++;
    }

    while ((*ptr++ = *src++) != '\0') { }

    return dest;
}

char *schr(const char *str, int c) {
    while (*str != '\0') {
        if (*str == (char)c) {
            return (char *)str;
        }
        str++;
    }

    if ((char)c == '\0') {
        return (char *)str;
    }

    return NULL;
}

int count_words(const char *str) {
    int count = 0;
    int in_word = 0;

    while (*str) {
        if (is_space(*str)) {
            in_word = 0;
        }
        else if (!in_word) {
            in_word = 1;
            count++;
        }
        str++;
    }

    return count;
}

const char *extract_word(const char *str, size_t *word_len) {
    while (*str != '\0' && is_space(*str)) {
        str++;
    }

    if (*str == '\0') {
        *word_len = 0;
        return str;
    }

    size_t len = 0;
    while (str[len] != '\0' && !is_space(str[len])) {
        len++;
    }

    *word_len = len;
    return str;
}

int extract_words(const char *str, const char *words[static MAX_WORDS], size_t word_lens[static MAX_WORDS]) {
    int count = 0;

    while (*str != '\0' && count < MAX_WORDS) {
        while (*str != '\0' && is_space(*str))
            str++;

        if (*str == '\0')
            break;

        const char *word_start = str;
        size_t len = 0;

        while (str[len] != '\0' && !is_space(str[len])) {
            len++;
        }

        int duplicate = 0;
        for (int i = 0; i < count; i++) {
            if (len == word_lens[i] && sncasecmp(word_start, words[i], len) == 0) {
                duplicate = 1;
                break;
            }
        }

        if (!duplicate) {
            words[count] = word_start;
            word_lens[count] = len;
            count++;
        }
        str += len;
    }
    return count;
}

const char *extract_phrase(const char *str, size_t *phrase_len) {
    const char *start = schr(str, '"');
    if (!start) {
        *phrase_len = 0;
        return str;
    }
    start++; // Move past the opening quote

    const char *end = schr(start, '"');
    if (!end) {
        *phrase_len = 0;
        return start;
    }

    *phrase_len = (size_t)(end - start);
    return start;
}

bool extract_wildcards(const char *str, const char **word1, size_t *len1, const char **word2, size_t *len2) {
    while (*str != '\0' && is_space(*str))
        str++;

    if (*str == '\0')
        return false;

    const char *star = schr(str, '*');
    if (!star)
        return false;

    *word1 = str;
    *len1 = (size_t)(star - str);

    const char *after_star = star + 1;
    size_t w2len = 0;

    while (after_star[w2len] != '\0' && !is_space(after_star[w2len]))
        w2len++;

    *word2 = after_star;
    *len2 = w2len;

    return (*len1 > 0 && *len2 > 0);
}
