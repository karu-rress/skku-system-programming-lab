/**
 *
 * 2026-Fall Semester
 * SWE2024 System Programming Lab
 *
 * library.h
 *
 * This file contains the allowed header files & bool definition
 * for the PA1 project.
 * Other standard library headers must not be included.
 *
 */

#ifndef _PA1_LIBRARY_H_
#define _PA1_LIBRARY_H_

// Allowed headers
#include <errno.h>
#include <fcntl.h>
#include <stdint.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

// As we cannot use <stdbool.h>, we define our own boolean type.
#define bool _Bool
#define true 1
#define false 0

#endif
