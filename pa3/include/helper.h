/**
 *
 * Fall 2026
 * SWE2024 System Programming Lab
 *
 * include/helper.h
 *
 * This file contains helper functions
 * for the common part of the PA3 project.
 *
 */

#ifndef _PA3_COMMON_HELPER_H_
#define _PA3_COMMON_HELPER_H_

#include <stddef.h>

// Backward compatibility for nullptr and nullptr_t in C23
#if defined(__STDC_VERSION__) && (__STDC_VERSION__ >= 202311L || (__STDC_VERSION__ >= 202000L && (defined(__clang__) ? __clang_major__ >= 16 : (defined(__GNUC__) && __GNUC__ >= 13))))
// Use the standard nullptr and nullptr_t
#else
#ifndef nullptr
#define nullptr ((void *)0)
#endif
typedef void *nullptr_t;
#endif

#include "pa3_error.h"
#include <pthread.h>
#include <stdint.h>
#include <sys/types.h>

typedef uint64_t pa3_seat_t;
extern bool sigint_received;

typedef enum {
    ACTION_INVALID = -1,
    ACTION_TERMINATION,
    ACTION_LOGIN,
    ACTION_BOOK,
    ACTION_CONFIRM_BOOKING,
    ACTION_CANCEL_BOOKING,
    ACTION_LOGOUT,
    ACTION_QUERY,
    ACTION_EXIT, // not used by server, added to make parsing easier
    ACTION_CLEAR_SCREEN, // not used by server, added to make parsing easier
} Action;

typedef struct {
    uint64_t username_length;
    uint64_t data_size;
    Action action;
    char *username;
    char *data;
} Request;

void default_request(Request *request);
void free_request(Request *request);

typedef struct {
    uint64_t data_size;
    int32_t code;
    uint8_t *data;
} Response;

void free_response(Response *response);

typedef struct {
    pa3_seat_t id;
    uint64_t amount_of_times_booked;
    uint64_t amount_of_times_canceled;
} SeatStats;

typedef struct {
    SeatStats stats;
    const char *user_who_booked;
    pthread_mutex_t mutex;
} Seat;

void setup_sigint_handler();

/// @brief Write all data to the file descriptor safely
/// @param fd File descriptor to write to
/// @param buf Buffer containing the data to write
/// @param count Number of bytes to write
/// @return The number of bytes written, or -1 on error
ssize_t safe_write(int32_t fd, const void *buf, size_t count);

/// @brief Read all data from the file descriptor safely
/// @param fd File descriptor to read from
/// @param buf Buffer to store the read data
/// @param count Number of bytes to read
/// @return The number of bytes read, or -1 on error
ssize_t safe_read(int32_t fd, void *buf, size_t count);

#endif
