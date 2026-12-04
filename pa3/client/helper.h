/**
 *
 * Fall 2026
 * SWE2024 System Programming Lab
 *
 * client/helper.h
 *
 * This file contains helper functions for the client-side
 * of the PA3 project.
 *
 */

#ifndef _PA3_CLIENT_HELPER_H_
#define _PA3_CLIENT_HELPER_H_

#include <helper.h>
#include <stdint.h>

Action to_action(const char *action_str);
ParsingError parse_request(Request *request, char *input, const char **active_user);
void free_input(char **input);

bool line_is_empty(const char *line);
bool evaluate(char *input, int32_t sockfd, const char **active_user);

/// @brief Send a request to the server through sockfd
/// @param sockfd The socket file descriptor to send the request through
/// @param request The request to send
void send_request(int32_t sockfd, Request *request);

/// @brief Receives a response from the server through sockfd
/// @param sockfd The socket file descriptor to receive the response from
/// @param response The response to receive
void receive_response(int32_t sockfd, Response *response);

/// @brief Terminates the connection to the server
/// @param sockfd The socket file descriptor to terminate the connection
/// @param active_user The active user to log out
void terminate(int32_t sockfd, const char *active_user);

#endif
