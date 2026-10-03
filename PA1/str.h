/**
 *
 * 2026-Fall Semester
 * SWE2024 System Programming Lab
 *
 * str.h
 *
 * This file contains the basic string functions
 * for the PA1 project.
 *
 */

#ifndef _PA1_STR_H_
#define _PA1_STR_H_

#include "library.h"

/// @brief Get the length of a string.
/// @param str The input string.
/// @return The length of the string.
size_t slen(const char *str);

/// @brief Copy a string.
/// @param dest The destination string.
/// @param src The source string.
/// @return A pointer to the destination string.
char *scpy(char *restrict dest, const char *restrict src);

/// @brief Compare two strings.
/// @param str1 The first string.
/// @param str2 The second string.
/// @return 0 if str1 == str2, <0 if str1 < str2, >0 if str1 > str2.
int scmp(const char *str1, const char *str2);

/// @brief Compare two strings, ignoring case for n characters.
/// @param str1 The first string.
/// @param str2 The second string.
/// @param n The number of characters to compare.
/// @return 0 if str1 == str2, <0 if str1 < str2, >0 if str1 > str2, ignoring case.
int sncasecmp(const char *str1, const char *str2, size_t n);

/// @brief Concatenate two strings.
/// @param dest The destination string.
/// @param src The source string.
/// @return A pointer to the destination string.
char *scat(char *restrict dest, const char *restrict src);

/// @brief Find the first occurrence of a character in a string.
/// @param str The input string.
/// @param c The character to find.
/// @return A pointer to the first occurrence of the character, or NULL if not found.
char *schr(const char *str, int c);

/// @brief Convert a character to lowercase.
/// @param c The input character.
/// @return The lowercase character if c is uppercase, otherwise c.
static inline char to_lower(char c) {
    if (c >= 'A' && c <= 'Z') {
        return c + ('a' - 'A');
    }
    return c;
}

/// @brief Check if a character is a whitespace character.
/// @param c The input character.
/// @return true if c is a whitespace character, false otherwise.
/// @note \n is NOT considered a whitespace in PA1!
static inline bool is_space(char c) {
    return (c == ' ' || c == '\t' || c == '\r' || c == '\v' || c == '\f');
}

/// @brief Count the number of words in a string.
/// @param str The input string.
/// @return The number of words in the string.
int count_words(const char *str);

#define MAX_WORDS 10

const char *extract_word(const char *str, size_t *word_len);
int extract_words(const char *str, const char *words[static MAX_WORDS], size_t word_lens[static MAX_WORDS]);
const char *extract_phrase(const char *str, size_t *phrase_len);
bool extract_wildcards(const char *str, const char **word1, size_t *len1, const char **word2, size_t *len2);

#endif