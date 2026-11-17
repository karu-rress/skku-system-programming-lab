// You're free to change any part of this code.
// You can add more arguments if needed to existing functions.
#include <arpa/inet.h>
#include <errno.h>
#include <netdb.h>
#include <netinet/in.h>
#include <poll.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>

#define MAXLINE 512
#define MAX_USERNAME 20
#define LISTEN_BACKLOG 5
#define N_CONNECTIONS 10000

#define SAFELY_RUN(call, exit_code) \
    if ((call) < 0) {               \
        perror(#call);              \
        exit(exit_code);            \
    }

int listenfd;

enum MessageType {
    NEW_USER,
    USER_LEFT,
    USER_MESSAGE,
};

typedef struct {
    enum MessageType type;
    char message[MAXLINE];
    char username[MAX_USERNAME];
} message;

enum ExitCode {
    EXIT_CODE_SUCCESS,
    EXIT_CODE_SOCKET_CREATION_FAILURE,
    EXIT_CODE_SELECT_FAILURE,
    EXIT_CODE_WRITE_FAILURE,
    EXIT_CODE_READ_FAILURE,
    EXIT_CODE_INVALID_ARGUMENTS,
    EXIT_CODE_INVALID_PORT_NUMBER,
    EXIT_CODE_ACCEPT_FAILURE,
    EXIT_CODE_BIND_FAILURE,
    EXIT_CODE_LISTEN_FAILURE,
};

/* Helper functions */
void exit_handler(void);
void sigint_handler(int sig);
long get_port(int argc, char *argv[]);
int create_listening_socket(long port);

/* Functions you might have to modify */

// You might not need to modify this
// Depending on your implementation
void handle_new_connection(struct pollfd *fds, nfds_t *nfds) {
    int conn_fd;
    struct sockaddr_in conn_address;
    int conn_address_len = sizeof(conn_address);

    SAFELY_RUN(conn_fd = accept(listenfd, (struct sockaddr *)&conn_address,
                   (socklen_t *)&conn_address_len),
        EXIT_CODE_ACCEPT_FAILURE)

    if (*nfds >= N_CONNECTIONS) { // No room left in the fds array
        close(conn_fd);
        return;
    }

    fds[*nfds].fd = conn_fd;
    fds[*nfds].events = POLLIN;
    (*nfds)++;
}

void handle_disconnection(nfds_t i, const char *username,
    struct pollfd *fds, nfds_t *nfds, size_t *n_clients) {

    if (*n_clients > 0)
        (*n_clients)--;

    printf("%s has left the chat. %zu active user%s.\n", username, (*n_clients), (*n_clients == 1) ? "" : "s");
    close(fds[i].fd);

    if (i != *nfds - 1) {
        fds[i] = fds[*nfds - 1];
    }
    fds[*nfds - 1] = (struct pollfd){0};

    if (*nfds != 0)
        (*nfds)--;
}

void broadcast_message(message msg, nfds_t i,
    const struct pollfd *fds, const nfds_t *nfds) {
    for (nfds_t j = 1; j < *nfds; j++) {
        if (j == i)
            continue;

        ssize_t n = write(fds[j].fd, (void *)&msg, sizeof(msg));
        if (n < 0) {
            perror("write");
        }
    }
}

void handle_client_data(nfds_t i,
    struct pollfd *fds,
    nfds_t *nfds,
    size_t *n_clients) {
    message msg;
    memset(&msg, 0, sizeof(msg));
    ssize_t n;

    if ((n = read(fds[i].fd, (void *)&msg, sizeof(msg))) > 0) {
        if (msg.type != NEW_USER && msg.type != USER_MESSAGE && msg.type != USER_LEFT)
            return;
        broadcast_message(msg, i, fds, nfds);

        switch (msg.type) {
        case NEW_USER:
            (*n_clients)++;
            printf("%s has joined the chat. %zu active user%s.\n", msg.username, (*n_clients), (*n_clients == 1) ? "" : "s");
            break;
        case USER_LEFT:
            if (*n_clients == 0)
                break;
            handle_disconnection(i, msg.username, fds, nfds, n_clients);
            break;
        case USER_MESSAGE: {
            size_t message_length = strnlen(msg.message, MAXLINE);

            if (message_length > 0 && msg.message[message_length - 1] == '\n')
                message_length--;

            printf("got %zu bytes from %s.\n", message_length, msg.username);
            break;
        }
        }
    }
    else if (n == 0 || errno == ECONNRESET) {
        // Client terminated, so the server does not need
        // to monitor the associated socket anymore
        handle_disconnection(i, "An unknown user", fds, nfds, n_clients);
    }
    else {
        perror("read");
        exit(EXIT_CODE_READ_FAILURE);
    }
}

int main(int argc, char *argv[]) {
    long port = get_port(argc, argv);
    signal(SIGINT, sigint_handler);
    signal(SIGPIPE, SIG_IGN); // A write to a closed client returns EPIPE instead of killing the server

    listenfd = create_listening_socket(port);

    struct pollfd fds[N_CONNECTIONS];
    memset(fds, 0, sizeof(fds));

    nfds_t nfds = 1;
    int timeout_msecs = -1; // Block indefinitely until an event occurs
    int ret;

    fds[0] = (struct pollfd){.fd = listenfd, .events = POLLIN};

    size_t n_clients = 0;

    while (1) {
        ret = poll(fds, nfds, timeout_msecs);

        if (ret > 0) {
            for (nfds_t i = 0; i < nfds; i++) {
                if (fds[i].revents & POLLIN) {
                    if (fds[i].fd == listenfd) {
                        handle_new_connection(fds, &nfds);
                    }
                    else {
                        handle_client_data(i, fds, &nfds, &n_clients);
                    }
                }
            }
        }
        else if (ret < 0) {
            return EXIT_CODE_SELECT_FAILURE;
        }
    }

    return 0;
}

// Helper functions
// You can remove these functions if you'd like
// I just added these functions to lessen the errors.
void exit_handler(void) {
    printf("Server has terminated!\n");
    close(listenfd);
}

void sigint_handler(int sig) {
    if (sig == SIGINT) {
        exit(EXIT_CODE_SUCCESS);
    }
}

long get_port(int argc, char *argv[]) {
    char *endptr;

    if (argc != 2) {
        printf("Usage: %s <port>\n", argv[0]);
        exit(EXIT_CODE_INVALID_ARGUMENTS);
    }

    long port = strtol(argv[1], &endptr, 10);

    if (*endptr != '\0') {
        printf("Invalid port number.\n");
        exit(EXIT_CODE_INVALID_PORT_NUMBER);
    }

    return port;
}

int create_listening_socket(long port) {
    struct sockaddr_in socket_address;

    SAFELY_RUN((listenfd = socket(PF_INET, SOCK_STREAM, IPPROTO_TCP)),
        EXIT_CODE_SOCKET_CREATION_FAILURE)
    atexit(exit_handler);

    memset((char *)&socket_address, 0, sizeof(socket_address));
    socket_address.sin_family = AF_INET;
    socket_address.sin_addr.s_addr = htonl(INADDR_ANY);
    socket_address.sin_port = htons(port);

    SAFELY_RUN(
        bind(listenfd, (struct sockaddr *)&socket_address, sizeof(socket_address)),
        EXIT_CODE_BIND_FAILURE)

    SAFELY_RUN(listen(listenfd, LISTEN_BACKLOG), EXIT_CODE_LISTEN_FAILURE)

    return listenfd;
}
