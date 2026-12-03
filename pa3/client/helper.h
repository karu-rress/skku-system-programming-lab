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

void send_request(int32_t sockfd, Request *request);
void receive_response(int32_t sockfd, Response *response);
void terminate(int32_t sockfd, const char *active_user);

#endif
