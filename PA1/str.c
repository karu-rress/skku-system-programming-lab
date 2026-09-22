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

char *scat(char *restrict dest, const char *restrict src) {
    char *ptr = dest;

    while (*ptr != '\0') {
        ptr++;
    }

    while ((*ptr++ = *src++) != '\0') { }

    return dest;
}

char *strchr(const char *str, int c) {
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

char to_lower(char c) {
    if (c >= 'A' && c <= 'Z') {
        return c + ('a' - 'A');
    }
    return c;
}