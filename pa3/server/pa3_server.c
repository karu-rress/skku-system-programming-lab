/**
 *
 * Fall 2026
 * SWE2024 System Programming Lab
 *
 * server/pa3_server.c
 *
 * This file contains the main function
 * for the server-side of the PA3 project.
 *
 */

#include "helper.h"
#include <arpa/inet.h>
#include <errno.h>
#include <helper.h>
#include <limits.h>
#include <netinet/in.h>
#include <pa3_error.h>
#include <poll.h>
#include <pthread.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>

#define ERROR_CHECK_SYS(expr)                                                                               \
    do {                                                                                                    \
        if ((expr) < 0) {                                                                                   \
            fprintf(stderr, "Error: %s failed at %s:%d: %s\n", #expr, __FILE__, __LINE__, strerror(errno)); \
            exit(EXIT_FAILURE);                                                                             \
        }                                                                                                   \
    } while (0)

#define ERROR_CHECK_PTHREAD(expr)                                                                                \
    do {                                                                                                         \
        int error_code = (expr);                                                                                 \
        if (error_code != 0) {                                                                                   \
            fprintf(stderr, "Error: %s failed at %s:%d: %s\n", #expr, __FILE__, __LINE__, strerror(error_code)); \
            exit(EXIT_FAILURE);                                                                                  \
        }                                                                                                        \
    } while (0)

bool sigint_received = false;

// Use pthread_mutex_lock when accessing 'PollSet'
static void add_to_pollset(PollSet *poll_set, int32_t notification_fd, int32_t connfd) {
    bool added = false;

    pthread_mutex_lock(&poll_set->mutex);
    if (poll_set->size < CLIENTS_PER_THREAD) {
        poll_set->set[poll_set->size] = (struct pollfd){
            .fd = connfd,
            .events = POLLIN,
            .revents = 0, /// TODO: required?
        };
        poll_set->size++;
        added = true;
    }
    pthread_mutex_unlock(&poll_set->mutex);

    if (added)
        notify_pollset(notification_fd);
    else
        close(connfd);
}

// This function is called within thread_func.
// Assuming you have already obtained the lock in thread_func, you do not need to lock the mutex here.
static void remove_from_pollset(ThreadData *restrict data, size_t *restrict i_ptr) {
    PollSet *poll_set = data->poll_set;
    size_t i = *i_ptr;

    // [0]: notification pipe
    if (i == 0 || i >= poll_set->size)
        return;

    close(poll_set->set[i].fd);

    for (size_t j = i; j < poll_set->size - 1; j++)
        poll_set->set[j] = poll_set->set[j + 1];

    poll_set->size--;
    poll_set->set[poll_set->size] = (struct pollfd){
        .fd = -1,
        .events = 0,
        .revents = 0,
    };
    *i_ptr = i;
}

// You have to poll the poll_set. When there is a file that is ready to be read,
// you have to lock the poll set to prevent cases where the poll set gets
// updated. You have to remember to unlock the poll set after you are done
// reading from it, including cases where you have to exit due to errors, or
// else your program might not be able to terminate without calling (p)kill.
void *thread_func(void *arg) {
    ThreadData *data = (ThreadData *)arg;
    PollSet *poll_set = data->poll_set;

    while (!sigint_received) {
        struct pollfd local_set[CLIENTS_PER_THREAD];
        size_t local_size;

        // With mutex lock, copy the current PollSet
        pthread_mutex_lock(&poll_set->mutex);
        local_size = poll_set->size;
        memcpy(local_set, poll_set->set, local_size * sizeof(*local_set));
        pthread_mutex_unlock(&poll_set->mutex);

        for (size_t i = 0; i < local_size; i++)
            local_set[i].revents = 0;

        int ready = poll(local_set, local_size, -1);
        if (ready < 0) {
            if (errno == EINTR)
                continue;
            perror("poll");
            break;
        }

        if (sigint_received)
            break;

        if (local_set[0].revents & POLLIN) {
            char noti;
            ssize_t received = safe_read(data->pipe_out_fd, &noti, sizeof(noti));
            if (received != (ssize_t)sizeof(noti) && !sigint_received) {
                fprintf(stderr, "Thread %zu: failed to read notification pipe\n", data->thread_index);
                break;
            }
        }

        if (local_set[0].revents & (POLLERR | POLLHUP | POLLNVAL)) {
            if (!sigint_received)
                fprintf(stderr, "Thread %zu: notification pipe error\n", data->thread_index);
            break;
        }

        for (size_t i = 1; i < local_size && !sigint_received; i++) {
            const int32_t connfd = local_set[i].fd;
            const short events = local_set[i].revents;
            bool should_disconnect = false;

            if (events & POLLIN) {
                Request request;
                default_request(&request);

                bool request_received = true;
                if (safe_read(connfd, &request.username_length, sizeof(request.username_length)) != (ssize_t)sizeof(request.username_length))
                    request_received = false;

                if (request_received) {
                    if (safe_read(connfd, &request.data_size, sizeof(request.data_size)) != (ssize_t)sizeof(request.data_size))
                        request_received = false;
                }

                if (request_received) {
                    if (safe_read(connfd, &request.action, sizeof(request.action)) != (ssize_t)sizeof(request.action))
                        request_received = false;
                }

                /// TODO: is this required...?
                if (request_received && (request.username_length > (SIZE_MAX - 1) || request.data_size > (SIZE_MAX - 1) || request.username_length > SSIZE_MAX || request.data_size > SSIZE_MAX)) {
                    request_received = false;
                }

                if (request_received && request.username_length > 0) {
                    request.username = malloc(request.username_length + 1);
                    if (request.username == nullptr) {
                        perror("malloc");
                        request_received = false;
                    }
                    else if (safe_read(connfd, request.username, request.username_length) != (ssize_t)request.username_length) {
                        /// TODO: free(request.username) here?
                        request_received = false;
                    }
                    else {
                        request.username[request.username_length] = '\0';
                    }
                }

                if (request_received && request.data_size > 0) {
                    request.data = malloc(request.data_size + 1);
                    if (request.data == nullptr) {
                        perror("malloc");
                        request_received = false;
                    }
                    else if (safe_read(connfd, request.data, request.data_size) != (ssize_t)request.data_size) {
                        /// TODO: free(request.data) here?
                        request_received = false;
                    }
                    else {
                        request.data[request.data_size] = '\0';
                    }
                }

                if (!request_received) {
                    free_request(&request);
                    should_disconnect = true;
                }
                else {
                    Response response = {
                        .data_size = 0,
                        .code = -1,
                        .data = nullptr,
                    };

                    response.code = handle_request(&request, &response, data->users, data->seats);
                    bool response_sent = true;
                    if (response.data_size > (uint64_t)SSIZE_MAX || (response.data_size > 0 && response.data == nullptr)) {
                        response_sent = false;
                    }

                    if (response_sent) {
                        if (safe_write(connfd, &response.data_size, sizeof(response.data_size)) != (ssize_t)sizeof(response.data_size))
                            response_sent = false;
                    }

                    if (response_sent) {
                        if (safe_write(connfd, &response.code, sizeof(response.code)) != (ssize_t)sizeof(response.code))
                            response_sent = false;
                    }

                    if (response_sent && response.data_size > 0) {
                        if (safe_write(connfd, response.data, response.data_size) != (ssize_t)response.data_size)
                            response_sent = false;
                    }

                    if (!response_sent)
                        should_disconnect = true;

                    free_request(&request);
                    free_response(&response);
                }
            }

            if (events & (POLLERR | POLLHUP | POLLNVAL))
                should_disconnect = true;

            if (should_disconnect) {
                pthread_mutex_lock(&poll_set->mutex);
                for (size_t j = 1; j < poll_set->size; j++) {
                    if (poll_set->set[j].fd == connfd) {
                        remove_from_pollset(data, &j);
                        break;
                    }
                }
                pthread_mutex_unlock(&poll_set->mutex);
            }
        }
    }

    // return nullptr, instead of pthread_exit(nullptr)
    return nullptr;
}

int main(int argc, char *argv[]) {
    setup_sigint_handler();

    if (argc != 2) {
        fprintf(stderr, "usage: %s <port>\n", argv[0]);
        return 1;
    }

    int listenfd;
    struct sockaddr_in saddr, caddr;

    Users users;
    setup_users(&users);

    Seat *seats = default_seats();
    int32_t n_cores = get_num_cores();

    pthread_t *tid_arr = malloc(sizeof(*tid_arr) * n_cores);
    ThreadData *data_arr = malloc(sizeof(*data_arr) * n_cores);
    int32_t (*pipe_fds)[2] = malloc(sizeof(*pipe_fds) * n_cores);

    for (int i = 0; i < n_cores; i++) {
        ERROR_CHECK_SYS(pipe(pipe_fds[i]));

        data_arr[i].thread_index = i;
        data_arr[i].pipe_out_fd = pipe_fds[i][0];
        data_arr[i].poll_set = create_poll_set(pipe_fds[i][0]);
        data_arr[i].users = &users;
        data_arr[i].seats = seats;
        ERROR_CHECK_PTHREAD(pthread_create(&tid_arr[i], nullptr, thread_func, &data_arr[i]));
    }

    ERROR_CHECK_SYS(listenfd = socket(AF_INET, SOCK_STREAM, 0));
    int opt = 1;
    ERROR_CHECK_SYS(setsockopt(listenfd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)));

    memset(&saddr, 0, sizeof(saddr));
    saddr.sin_family = AF_INET;
    saddr.sin_addr.s_addr = htonl(INADDR_ANY);
    saddr.sin_port = htons(strtoull(argv[1], nullptr, 10));

    ERROR_CHECK_SYS(bind(listenfd, (struct sockaddr *)&saddr, sizeof(saddr)));
    ERROR_CHECK_SYS(listen(listenfd, 10));

    struct pollfd main_thread_poll_set[2];
    memset(main_thread_poll_set, 0, sizeof(main_thread_poll_set));
    main_thread_poll_set[0].fd = STDIN_FILENO;
    main_thread_poll_set[0].events = POLLIN;
    main_thread_poll_set[1].fd = listenfd;
    main_thread_poll_set[1].events = POLLIN;

    while (!sigint_received) {
        if (poll(main_thread_poll_set, 2, -1) < 0) {
            if (errno == EINTR) {
                continue;
            }
            perror("poll");
            exit(EXIT_FAILURE);
        }

        if (main_thread_poll_set[0].revents & POLLIN) {
            if (check_stdin_for_termination() == true) {
                kill(getpid(), SIGINT);
                continue;
            }
        }
        else if (main_thread_poll_set[1].revents & POLLIN) {
            uint32_t caddrlen = sizeof(caddr);
            int connfd = accept(listenfd, (struct sockaddr *)&caddr, &caddrlen);
            if (connfd < 0) {
                if (errno == EINTR) {
                    continue;
                }
                puts("accept() failed");
                exit(EXIT_FAILURE);
            }

            printf("Accepted connection from client\n");
            ssize_t pollset_i;
            do {
                pollset_i = find_suitable_pollset(data_arr, n_cores);
            } while (pollset_i == -1);
            add_to_pollset(data_arr[pollset_i].poll_set, pipe_fds[pollset_i][1],
                connfd);
        }
    }

    return terminate_after_cleanup(pipe_fds, tid_arr, data_arr, n_cores, listenfd,
        &users, seats);
}
