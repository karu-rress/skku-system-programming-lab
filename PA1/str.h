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

size_t slen(const char *str);
char *scpy(char *restrict dest, const char *restrict src);
int scmp(const char *str1, const char *str2);
char *scat(char *restrict dest, const char *restrict src);
char *strchr(const char *str, int c);

char to_lower(char c);

#endif