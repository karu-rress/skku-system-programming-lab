/**
 *
 * Fall 2026
 * SWE2024 System Programming Lab
 *
 * client/handle_response.h
 *
 * The handle_response function
 * for PA3 project
 *
 */

#ifndef _PA3_HANDLE_RESPONSE_H_
#define _PA3_HANDLE_RESPONSE_H_

#include <helper.h>

/// @brief Handle the response from the server based on the action and print appropriate messages.
/// @param action The action to handle
/// @param request The request that was sent
/// @param response The response from the server
/// @param active_user A pointer to the active user
/// @return The error code from the response, or -1 if the action is invalid
int32_t handle_response(
    Action action,
    const Request *restrict request,
    const Response *restrict response,
    const char **restrict active_user);

#endif
