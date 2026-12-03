/**
 *
 * Fall 2026
 * SWE2024 System Programming Lab
 *
 * client/pa3_client.c
 *
 * This file contains the main function
 * for the client-side of the PA3 project.
 *
 */

#include "handle_response.h"
#include "helper.h"
#include <arpa/inet.h>
#include <ctype.h>
#include <editline/readline.h>
#include <errno.h>
#include <helper.h>
#include <limits.h>
#include <netdb.h>
#include <netinet/in.h>
#include <pa3_error.h>
#include <poll.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>

const char *active_user = nullptr;
bool sigint_received = false;

// Sets up a socket on the given hostname and port and returns the sockfd.
static int32_t get_socket(char *hostname, uint64_t port) {
    if (hostname == nullptr || hostname[0] == '\0') {
        fprintf(stderr, "Invalid hostname\n");
        return -1;
    }

    if (port == 0 || port > UINT16_MAX) {
        fprintf(stderr, "Invalid port number\n");
        return -1;
    }

    struct addrinfo hints, *res = nullptr;
    memset(&hints, 0, sizeof(hints));
    hints = (struct addrinfo){
        .ai_family = AF_INET,
        .ai_socktype = SOCK_STREAM,
        .ai_protocol = IPPROTO_TCP,
    };

    int err = getaddrinfo(hostname, nullptr, &hints, &res);
    if (err != 0) {
        fprintf(stderr, "getaddrinfo: %s\n", gai_strerror(err));
        return -1;
    }

    struct sockaddr_in server_addr = *(struct sockaddr_in *)res->ai_addr;
    server_addr.sin_port = htons((uint16_t)port);

    freeaddrinfo(res);

    int conn_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (conn_fd < 0) {
        perror("socket");
        return -1;
    }

    if (connect(conn_fd, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        int saved_errno = errno;
        close(conn_fd);
        errno = saved_errno;
        perror("connect");
        return -1;
    }

    return conn_fd;
}

int main(int argc, char *argv[]) {
    setup_sigint_handler();

    if (argc < 3) {
        fprintf(stderr, "usage: %s <IP address> <port>\n", argv[0]);
        exit(EXIT_FAILURE);
    }

    int32_t sockfd = get_socket(argv[1], strtoull(argv[2], nullptr, 10));
    if (sockfd < 0) {
        return EXIT_FAILURE;
    }

    if (argc > 3) {
        const char *filename = argv[3];
        FILE *file = fopen(filename, "r");
        if (file == nullptr) {
            fprintf(stderr, "%s: %s: %s\n", argv[0], filename, strerror(errno));
            exit(1);
        }

        size_t len;
        while (true) {
            char *line = nullptr;
            if (getline(&line, &len, file) == -1)
                break;

            line[strlen(line) - 1] = '\0';

            if (!line_is_empty(line))
                if (!evaluate(line, sockfd, &active_user)) {
                    break;
                }
        }
        fclose(file);
    }
    else {
        while (true) {
            char *input = nullptr;

            if (((input = readline("")) == nullptr) || sigint_received)
                break;

            add_history(input);
            if (!evaluate(input, sockfd, &active_user))
                break;
        }
    }

    terminate(sockfd, active_user);
    active_user = nullptr;
    close(sockfd);

    return 0;
}
