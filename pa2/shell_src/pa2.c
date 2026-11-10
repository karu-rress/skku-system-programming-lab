/**
 *
 * Fall 2026
 * SWE2024 System Programming Lab
 *
 * pa2.c
 *
 * Main entry point for the shell
 *
 */

#include "pa2.h"
#include "helper.h"

#include <ctype.h>
#include <editline/readline.h>
#include <fcntl.h>
#include <signal.h>

int main(int argc, char *argv[]) {
    status_t last_status = 0;
    struct sigaction sa;
    Jobs jobs;

    rl_catch_signals = 0;
    memset(&sa, 0, sizeof sa);
    memset(&jobs, 0, sizeof jobs);
    set_jobs_global(&jobs);

    // The shell should ignore these signals
    sa.sa_handler = SIG_IGN;
    sa.sa_flags = 0;
    sigaction(SIGQUIT, &sa, nullptr);
    sigaction(SIGTTIN, &sa, nullptr);
    sigaction(SIGTTOU, &sa, nullptr);

    // but SIGTSTP needs SA_RESTART flag!
    sa.sa_flags = SA_RESTART;
    sigaction(SIGTSTP, &sa, nullptr);

    // SIGINT and SIGCHLD need appropriate handlers
    sa.sa_handler = sigint_handler;
    sa.sa_flags = 0;
    sigaction(SIGINT, &sa, nullptr);

    sa.sa_handler = sigchld_handler;
    sa.sa_flags = SA_RESTART;
    sigaction(SIGCHLD, &sa, nullptr);

    if (argc > 1) {
        const char *filename = argv[1];
        FILE *file = fopen(filename, "r");
        if (file == nullptr) {
            fprintf(stderr, "pa2sh: %s: %s\n", filename, strerror(errno));
            exit(1);
        }

        size_t len = 0;
        char *line = nullptr;
        while (getline(&line, &len, file) != -1) {
            if (!line_is_empty(line))
                last_status = evaluate(&line, &jobs, last_status);
        }
        // TODO: free?
        // free(line);
        // fclose(file);
    }
    else {
        while (true) {
            char *cmd = nullptr;
            if (pending_sigchld)
                last_status = handle_pending_sigchld();

            if ((cmd = readline("$ ")) == nullptr) {
                if (pending_sigint) {
                    last_status = handle_pending_sigint();
                    continue;
                }
                break;
            }

            if (line_is_empty(cmd)) {
                free(cmd);
                continue;
            }

            if (pending_sigchld)
                last_status = handle_pending_sigchld();

            add_history(cmd);
            last_status = evaluate(&cmd, &jobs, last_status);
            if (pending_sigchld)
                last_status = handle_pending_sigchld();
        }
    }

    return last_status;
}
