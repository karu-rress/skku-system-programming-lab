/**
 *
 * Fall 2026
 * SWE2024 System Programming Lab
 *
 * server/handle_request.c
 *
 * This file contains request handling functions
 * for the server-side of the PA3 project.
 *
 */

#include "helper.h"
#include <errno.h>
#include <helper.h>
#include <pa3_error.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static ssize_t lock_user(Users *restrict users, const char *restrict username);

/// @note On success, the user remains locked
[[gnu::nonnull(3)]] static bool lock_active_user(
    Users *restrict users,
    const char *restrict username,
    size_t *restrict uid_ptr);

static void unlock_user(Users *users, size_t uid);

static LoginErrorCode login_existing_user(const Request *restrict request,
    Users *restrict users, size_t uid);

static bool has_request_data(const Request *request);

[[gnu::nonnull(2)]] static bool parse_seat_number(
    const Request *restrict request, pa3_seat_t *restrict seat_number);

LoginErrorCode handle_login_request(const Request *restrict request,
    [[maybe_unused]] Response *restrict response, Users *restrict users);

BookErrorCode handle_book_request(const Request *restrict request,
    [[maybe_unused]] Response *restrict response,
    Users *restrict users, Seat *restrict seats);

ConfirmBookingErrorCode handle_confirm_booking_request(const Request *restrict request,
    Response *restrict response, Users *restrict users, Seat *restrict seats);

CancelBookingErrorCode handle_cancel_booking_request(const Request *restrict request,
    [[maybe_unused]] Response *restrict response,
    Users *restrict users, Seat *restrict seats);

LogoutErrorCode handle_logout_request(const Request *restrict request,
    [[maybe_unused]] Response *restrict response, Users *restrict users);

QueryErrorCode handle_query_request(const Request *restrict request,
    Response *restrict response, Seat *restrict seats);

int32_t handle_request(const Request *request,
    Response *response, Users *users, Seat *seats) {
    switch (request->action) {
    case ACTION_LOGIN:
        return handle_login_request(request, response, users);
    case ACTION_BOOK:
        return handle_book_request(request, response, users, seats);
    case ACTION_CONFIRM_BOOKING:
        return handle_confirm_booking_request(request, response, users, seats);
    case ACTION_CANCEL_BOOKING:
        return handle_cancel_booking_request(request, response, users, seats);
    case ACTION_LOGOUT:
        return handle_logout_request(request, response, users);
    case ACTION_QUERY:
        return handle_query_request(request, response, seats);
    case ACTION_TERMINATION:
        /// TODO: (check if this is right)
        [[fallthrough]];
    default:
        printf("Invalid action received: %d\n", request->action);
        return -1;
    }
}

static ssize_t lock_user(Users *restrict users, const char *restrict username) {
    if (users == nullptr || username == nullptr || username[0] == '\0') {
        return -1;
    }

    pthread_mutex_lock(&users->array_mutex);
    ssize_t uid = find_user(users, username);
    if (uid >= 0) {
        pthread_mutex_lock(&users->user_mutex[uid]);
    }
    pthread_mutex_unlock(&users->array_mutex);

    return uid;
}

[[gnu::nonnull(3)]] static bool lock_active_user(Users *restrict users,
    const char *restrict username, size_t *restrict uid_ptr) {
    ssize_t uid = lock_user(users, username);
    if (uid < 0)
        return false;

    if (!users->array[uid].logged_in) {
        unlock_user(users, uid);
        return false;
    }

    *uid_ptr = (size_t)uid;
    return true;
}

static void unlock_user(Users *users, size_t uid) {
    pthread_mutex_unlock(&users->user_mutex[uid]);
}

static LoginErrorCode login_existing_user(const Request *restrict request,
    Users *restrict users, size_t uid) {
    LoginErrorCode result = LOGIN_ERROR_SUCCESS;

    if (!validate_password(request->data, users->array[uid].hashed_password))
        result = LOGIN_ERROR_INCORRECT_PASSWORD;
    else if (users->array[uid].logged_in) // already logged in
        result = LOGIN_ERROR_ACTIVE_USER;
    else
        users->array[uid].logged_in = true;

    unlock_user(users, uid);
    return result;
}

static bool has_request_data(const Request *request) {
    return request != nullptr && request->data != nullptr
        && request->data_size > 0 && request->data[0] != '\0';
}

[[gnu::nonnull(2)]] static bool parse_seat_number(const Request *restrict request,
    pa3_seat_t *restrict seat_number) {
    if (!has_request_data(request)) {
        return false;
    }

    errno = 0;
    char *endptr = nullptr;
    long value = strtol(request->data, &endptr, 10);

    if (errno == ERANGE || endptr == request->data || *endptr != '\0' || value < 1 || value > NUM_SEATS) {
        return false;
    }

    *seat_number = (pa3_seat_t)value;
    return true;
}

LoginErrorCode handle_login_request(const Request *restrict request,
    [[maybe_unused]] Response *restrict response, Users *restrict users) {

    if (request->username == nullptr || request->username_length == 0 || request->username[0] == '\0')
        return LOGIN_ERROR_NO_USERNAME_AND_PASSWORD;

    if (!has_request_data(request))
        return LOGIN_ERROR_NO_PASSWORD;

    // The user exists
    pthread_mutex_lock(&users->array_mutex);
    ssize_t uid = find_user(users, request->username);
    if (uid >= 0) {
        pthread_mutex_lock(&users->user_mutex[uid]);
        pthread_mutex_unlock(&users->array_mutex);
        return login_existing_user(request, users, uid);
    }
    pthread_mutex_unlock(&users->array_mutex);

    char hashed_password[HASHED_PASSWORD_SIZE] = "";
    hash_password(request->data, hashed_password);

    // Another user might have added when hashing!
    pthread_mutex_lock(&users->array_mutex);
    uid = find_user(users, request->username);
    if (uid >= 0) {
        pthread_mutex_lock(&users->user_mutex[uid]);
        pthread_mutex_unlock(&users->array_mutex);
        return login_existing_user(request, users, uid);
    }

    if (users->size >= users->capacity) {
        pthread_mutex_unlock(&users->array_mutex);
        return -1;
    }

    uid = add_user(users, request->username, hashed_password);
    pthread_mutex_lock(&users->user_mutex[uid]);
    users->array[uid].logged_in = true;
    pthread_mutex_unlock(&users->array_mutex);
    unlock_user(users, uid);

    return LOGIN_ERROR_SUCCESS;
}

BookErrorCode handle_book_request(const Request *restrict request,
    [[maybe_unused]] Response *restrict response,
    Users *restrict users, Seat *restrict seats) {
    size_t uid;
    if (!lock_active_user(users, request->username, &uid))
        return BOOK_ERROR_USER_NOT_LOGGED_IN;

    if (!has_request_data(request)) {
        unlock_user(users, uid);
        return BOOK_ERROR_NO_DATA;
    }

    pa3_seat_t seat_number;
    if (!parse_seat_number(request, &seat_number)) {
        unlock_user(users, uid);
        return BOOK_ERROR_SEAT_OUT_OF_RANGE;
    }

    char *username = strdup(request->username);
    if (username == nullptr) {
        unlock_user(users, uid);
        return -1;
    }

    Seat *seat = &seats[seat_number - 1];
    pthread_mutex_lock(&seat->mutex);
    if (seat->user_who_booked != nullptr) { // seat is already booked
        pthread_mutex_unlock(&seat->mutex);
        unlock_user(users, uid);
        free(username);
        return BOOK_ERROR_SEAT_UNAVAILABLE;
    }

    seat->user_who_booked = username;
    seat->stats.amount_of_times_booked++;
    pthread_mutex_unlock(&seat->mutex);
    unlock_user(users, uid);
    return BOOK_ERROR_SUCCESS;
}

ConfirmBookingErrorCode handle_confirm_booking_request(const Request *restrict request,
    Response *restrict response, Users *restrict users, Seat *restrict seats) {
    size_t uid;
    if (!lock_active_user(users, request->username, &uid))
        return CONFIRM_BOOKING_ERROR_USER_NOT_LOGGED_IN;

    if (!has_request_data(request)) {
        unlock_user(users, uid);
        return CONFIRM_BOOKING_ERROR_NO_DATA;
    }

    bool show_available = false;
    if (strcmp(request->data, "available") == 0) {
        show_available = true;
    }
    else if (strcmp(request->data, "booked") != 0) { // Neither "available" nor "booked"
        unlock_user(users, uid);
        return CONFIRM_BOOKING_ERROR_INVALID_DATA;
    }

    pa3_seat_t seat_numbers[NUM_SEATS];
    size_t count = 0;

    for (size_t i = 0; i < NUM_SEATS; i++) {
        pthread_mutex_lock(&seats[i].mutex);

        bool mathces = (show_available)
            ? (seats[i].user_who_booked == nullptr)
            : (seats[i].user_who_booked != nullptr && strcmp(seats[i].user_who_booked, request->username) == 0);

        if (mathces)
            seat_numbers[count++] = seats[i].stats.id;

        pthread_mutex_unlock(&seats[i].mutex);
    }

    unlock_user(users, uid);

    if (count > 0) {
        response->data_size = count * sizeof(pa3_seat_t);
        response->data = malloc(response->data_size);
        if (response->data == nullptr) {
            response->data_size = 0;
            return -1;
        }
        memcpy(response->data, seat_numbers, response->data_size);
    }

    return CONFIRM_BOOKING_ERROR_SUCCESS;
}

CancelBookingErrorCode handle_cancel_booking_request(const Request *restrict request,
    [[maybe_unused]] Response *restrict response,
    Users *restrict users, Seat *restrict seats) {
    size_t uid;
    if (!lock_active_user(users, request->username, &uid))
        return CANCEL_BOOKING_ERROR_USER_NOT_LOGGED_IN;

    if (!has_request_data(request)) {
        unlock_user(users, uid);
        return CANCEL_BOOKING_ERROR_NO_DATA;
    }

    pa3_seat_t seat_number;
    if (!parse_seat_number(request, &seat_number)) {
        unlock_user(users, uid);
        return CANCEL_BOOKING_ERROR_SEAT_OUT_OF_RANGE;
    }

    Seat *seat = &seats[seat_number - 1];
    pthread_mutex_lock(&seat->mutex);
    if (seat->user_who_booked == nullptr || strcmp(seat->user_who_booked, request->username) != 0) {
        pthread_mutex_unlock(&seat->mutex);
        unlock_user(users, uid);
        return CANCEL_BOOKING_ERROR_SEAT_NOT_BOOKED_BY_USER;
    }

    free((void *)seat->user_who_booked);
    seat->user_who_booked = nullptr;
    seat->stats.amount_of_times_canceled++;
    pthread_mutex_unlock(&seat->mutex);
    unlock_user(users, uid);
    return CANCEL_BOOKING_ERROR_SUCCESS;
}

LogoutErrorCode handle_logout_request(const Request *restrict request,
    [[maybe_unused]] Response *restrict response, Users *restrict users) {
    if (request->username == nullptr || request->username[0] == '\0')
        return LOGOUT_ERROR_USER_NOT_FOUND;

    ssize_t uid = lock_user(users, request->username);
    if (uid < 0)
        return LOGOUT_ERROR_USER_NOT_FOUND;

    if (!users->array[uid].logged_in) {
        unlock_user(users, uid);
        return LOGOUT_ERROR_USER_NOT_LOGGED_IN;
    }

    users->array[uid].logged_in = false;
    unlock_user(users, uid);
    return LOGOUT_ERROR_SUCCESS;
}

QueryErrorCode handle_query_request(const Request *restrict request,
    Response *restrict response, Seat *restrict seats) {
    if (!has_request_data(request))
        return QUERY_ERROR_NO_DATA;

    pa3_seat_t seat_number;
    if (!parse_seat_number(request, &seat_number))
        return QUERY_ERROR_SEAT_OUT_OF_RANGE;

    Seat *seat = &seats[seat_number - 1];
    pthread_mutex_lock(&seat->mutex);
    SeatStats stats = seat->stats;
    pthread_mutex_unlock(&seat->mutex);

    response->data = malloc(sizeof(stats));
    if (response->data == nullptr)
        return -1;

    memcpy(response->data, &stats, sizeof(stats));
    response->data_size = sizeof(stats);
    return QUERY_ERROR_SUCCESS;
}
