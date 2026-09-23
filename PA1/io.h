/**
 *
 * 2026-Fall Semester
 * SWE2024 System Programming Lab
 *
 * io.h
 *
 * This file contains the basic I/O functions
 * for the PA1 project.
 *
 */
#ifndef _PA1_IO_H_
#define _PA1_IO_H_

#include "library.h"
#include "str.h"

#define STDIN_BUFFER_SIZE 4096

void printerr(const char *err_msg);

void print(const char *msg);
// is buffering needed?
// void println(const char *msg);

ssize_t scanln(char *buf, size_t max_len);



#endif