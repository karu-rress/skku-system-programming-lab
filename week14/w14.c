#define _GNU_SOURCE

#include <arpa/inet.h>
#include <bsd/libutil.h>
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <netinet/in.h>
#include <pthread.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <syslog.h>
#include <unistd.h>

#define ABORT(msg_func, mode, expr, ref_val)                  \
    do {                                                      \
        if ((expr) == ref_val) {                              \
            msg_func(mode, "%s: %s", #expr, strerror(errno)); \
            exit(EXIT_FAILURE);                               \
        }                                                     \
    } while (0)

#define CHECK_ERROR_SYSCALL(expr) ABORT(fprintf, stderr, expr, -1)
#define CHECK_ERROR_STDLIB(expr) ABORT(fprintf, stderr, expr, NULL)
#define CHECK_ERROR_SYSCALL_SYSLOG(expr) ABORT(syslog, LOG_ERR, expr, -1)
#define CHECK_ERROR_STDLIB_SYSLOG(expr) ABORT(syslog, LOG_ERR, expr, NULL)

static struct pidfh *pidfile;

void close_fds() {
    DIR *dir;
    CHECK_ERROR_STDLIB(dir = opendir("/proc/self/fd"));
    int dir_fd;
    CHECK_ERROR_SYSCALL(dir_fd = dirfd(dir));

    struct dirent *entry;
    while ((entry = readdir(dir)) != NULL) {
        if (entry->d_name[0] == '.')
            continue;
        char *endptr;
        errno = 0;
        uint64_t fd = strtoull(entry->d_name, &endptr, 10);
        if (errno == ERANGE || fd > INT_MAX || *endptr != '\0' || fd < 3 || fd == (uint64_t)dir_fd)
            continue;
        close((int)fd);
    }
    closedir(dir);
}

void reset_signal_handlers_and_mask() {
    struct sigaction sa;
    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = SIG_DFL;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;
    for (int sig = 1; sig < NSIG; sig++) {
        if (sig == SIGKILL || sig == SIGSTOP)
            continue;
        sigaction(sig, &sa, NULL);
    }
    sigprocmask(SIG_SETMASK, &sa.sa_mask, NULL);
}

void sanitize_environment_variables() {
    CHECK_ERROR_SYSCALL(setenv("PATH", "/usr/sbin:/usr/bin:/sbin:/bin", 1));
}

void redirect_to_null_device() {
    int null_fd;
    CHECK_ERROR_SYSCALL(null_fd = open("/dev/null", O_RDWR));
    CHECK_ERROR_SYSCALL(dup2(null_fd, STDOUT_FILENO));
    CHECK_ERROR_SYSCALL(dup2(null_fd, STDIN_FILENO));
    CHECK_ERROR_SYSCALL(dup2(null_fd, STDERR_FILENO));
    CHECK_ERROR_SYSCALL(close(null_fd));
}

extern int pidfile_remove(struct pidfh *pfh);

void drop_privileges(const char *uid_s, const char *gid_s) {
    // Drop privileges if running as root
    if (geteuid() == 0) {
        uid_t uid = (uid_t)strtoul(uid_s, NULL, 10);
        gid_t gid = (gid_t)strtoul(gid_s, NULL, 10);

        CHECK_ERROR_SYSCALL_SYSLOG(setgid(gid));
        CHECK_ERROR_SYSCALL_SYSLOG(setuid(uid));
    }
}

// Manage one client
void *echo_thread(void *arg) {
    int connfd = *(int *)arg;
    pthread_detach(pthread_self());
    free(arg);

    struct sockaddr_in peer_addr;
    socklen_t peer_addr_len = sizeof(peer_addr);
    char client_ip[INET_ADDRSTRLEN];

    if (getpeername(connfd, (struct sockaddr *)&peer_addr, &peer_addr_len) == -1) {
        close(connfd);
        return NULL;
    }

    if (inet_ntop(AF_INET, &peer_addr.sin_addr, client_ip, sizeof(client_ip)) == NULL) {
        close(connfd);
        return NULL;
    }

    int client_port = ntohs(peer_addr.sin_port);
    char buffer[4096];

    while (1) {
        ssize_t n = read(connfd, buffer, sizeof(buffer));
        if (n == 0) {
            break;
        }
        if (n < 0 && errno == EINTR) {
            continue;
        }

        ssize_t total_written = 0;
        while (total_written < n) {
            ssize_t written = write(connfd, buffer + total_written, n - total_written);
            if (written < 0) {
                break;
            }
            total_written += written;
        }

        syslog(LOG_INFO, "Echoed %zd bytes to client %s:%d", total_written, client_ip, client_port);
    }

    close(connfd);
    return NULL;
}

void do_daemon_work() {
    int listenfd;
    int reuse_addr = 1;
    struct sockaddr_in server_addr;
    struct sigaction sa;

    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = SIG_IGN;
    sigemptyset(&sa.sa_mask);
    CHECK_ERROR_SYSCALL_SYSLOG(sigaction(SIGPIPE, &sa, NULL));

    CHECK_ERROR_SYSCALL_SYSLOG(listenfd = socket(AF_INET, SOCK_STREAM, 0));
    CHECK_ERROR_SYSCALL_SYSLOG(setsockopt(listenfd, SOL_SOCKET, SO_REUSEADDR,
        &reuse_addr, sizeof(reuse_addr)));

    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = htonl(INADDR_ANY);
    server_addr.sin_port = htons(1398);

    CHECK_ERROR_SYSCALL_SYSLOG(bind(listenfd, (struct sockaddr *)&server_addr,
        sizeof(server_addr)));
    CHECK_ERROR_SYSCALL_SYSLOG(listen(listenfd, SOMAXCONN));

    while (1) {
        int *connfdp = malloc(sizeof(*connfdp));
        if (connfdp == NULL) {
            syslog(LOG_ERR, "malloc: %s", strerror(errno));
            continue;
        }

        *connfdp = accept(listenfd, NULL, NULL);
        if (*connfdp == -1) {
            int saved_errno = errno;
            free(connfdp);
            if (saved_errno == EINTR)
                continue;
            continue;
        }

        pthread_t tid;
        int thread_error = pthread_create(&tid, NULL, echo_thread, connfdp);
        if (thread_error != 0) {
            close(*connfdp);
            free(connfdp);
            continue;
        }
    }
}

void handle_exit() {
    pidfile_remove(pidfile);
}

int main() {
    int fds[5];
    for (int i = 0; i < 5; i++) {
        char filename[NAME_MAX];
        snprintf(filename, sizeof(filename), "file%d.txt", i);
        CHECK_ERROR_SYSCALL(fds[i] = open(filename, O_WRONLY | O_CREAT, 0644));
    }

    close_fds();
    reset_signal_handlers_and_mask();
    sanitize_environment_variables();

    int pipefd[2], pid;
    CHECK_ERROR_SYSCALL(pipe(pipefd));
    CHECK_ERROR_SYSCALL(dup2(pipefd[0], STDIN_FILENO));

    char done;
    char pidpath[PATH_MAX];
    const char *rundir = secure_getenv("XDG_RUNTIME_DIR");
    if (geteuid() == 0 || rundir == NULL)
        rundir = "/var/run";
    snprintf(pidpath, sizeof(pidpath), "%s/2024315774_echo.pid", rundir);
    CHECK_ERROR_STDLIB(pidfile = pidfile_open(pidpath, 0600, NULL));
    CHECK_ERROR_SYSCALL(pid = fork());

    if (pid == 0) {
        close(pipefd[0]);
        CHECK_ERROR_SYSCALL(setsid());
        int daemon_pid;
        CHECK_ERROR_SYSCALL(daemon_pid = fork());
        if (daemon_pid == 0) {
            openlog("2024315774_echo", LOG_PID, LOG_DAEMON);

            redirect_to_null_device();
            umask(0);
            CHECK_ERROR_SYSCALL(chdir("/"));

            CHECK_ERROR_SYSCALL(pidfile_write(pidfile));

            if (geteuid() == 0) {
                const char *suid, *sgid;
                CHECK_ERROR_STDLIB_SYSLOG(suid = secure_getenv("SUDO_UID"));
                CHECK_ERROR_STDLIB_SYSLOG(sgid = secure_getenv("SUDO_GID"));
                drop_privileges(suid, sgid);
            }

            CHECK_ERROR_SYSCALL_SYSLOG(write(pipefd[1], "1", 1));
            CHECK_ERROR_SYSCALL_SYSLOG(close(pipefd[1]));
            CHECK_ERROR_SYSCALL_SYSLOG(atexit(handle_exit));
            do_daemon_work();
        }
        else
            return EXIT_SUCCESS;
    }
    else {
        close(pipefd[1]);
        ssize_t n = read(pipefd[0], &done, 1);
        close(pipefd[0]);
        if (n != 1) {
            fprintf(stderr, "daemon failed to start (see journalctl)\n");
            return EXIT_FAILURE;
        }
        return EXIT_SUCCESS;
    }
}
