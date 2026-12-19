#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <unistd.h>

volatile sig_atomic_t parent_pending_acks = 0; // int
/// @brief A `bool` flag to indicate if a SIGALRM is pending
volatile sig_atomic_t parent_pending_sigalrm = 0; // bool
volatile sig_atomic_t child_pending_signals = 0; // int
/// @brief A `bool` flag to indicate if a SIGINT is pending
volatile sig_atomic_t child_pending_termination = 0; // bool

// The pid of the other process, parent or child
pid_t other_process_pid;

/// @brief Set up a signal handler
/// @param action `sigaction` struct to set up
/// @param signal The signal to handle
/// @param handler Signal handler function
/// @note Assuming `action` is already initialized with `memset()`
void set_signal(struct sigaction action, int signal, void (*handler)(int)) {
    action.sa_handler = handler; // Set the signal handler function
    sigemptyset(&action.sa_mask); // No additional signals to block during handler
    action.sa_flags = 0; // No special flags
    sigaction(signal, &action, NULL); // Set the signal action
}

void parent_ack_handler(int sig) {
    parent_pending_acks++; // Received an ack
}

void parent_alarm_handler(int sig) {
    parent_pending_sigalrm = 1; // Alarm triggered
}

void child_signal_handler(int sig) {
    child_pending_signals++; // Received a signal
}

void child_sigint_handler(int sig) {
    child_pending_termination = 1; // Received termination signal
}

void parent_handle_pending_signals(long *num_acks_received, long num_signal_to_send) {
    // Receive pending acks
    while (parent_pending_acks > 0) {
        parent_pending_acks--;
        (*num_acks_received)++;
    }

    // Handle pending SIGALRM
    if (parent_pending_sigalrm) {
        parent_pending_sigalrm = 0; // Reset to 0

        // Received all acks?
        if (*num_acks_received >= num_signal_to_send) {
            // Send SIGINT to child
            puts("all signals have been sent!");
            kill(other_process_pid, SIGINT); // terminate child
            exit(EXIT_SUCCESS); // terminate parent
        }

        // Send signal
        long remaining = num_signal_to_send - *num_acks_received;
        printf("sender: total remaining signals(s): %ld\n", remaining); // maybe a typo..?
        kill(other_process_pid, SIGUSR1);

        // Set up the next alarm
        alarm(1);
    }
}

void child_handle_pending_signals(long *num_signal_received) {
    // Receive pending SIGUSR1 signals
    while (child_pending_signals > 0) {
        child_pending_signals--;
        (*num_signal_received)++;

        printf("receiver: received signal #%ld and sending ack\n", *num_signal_received);
        kill(other_process_pid, SIGUSR1); // send ack to parent
    }

    // if SIGINT received
    if (child_pending_termination) {
        printf("receiver: received %ld signals\n", *num_signal_received);
        exit(EXIT_SUCCESS); // terminate child
    }
}

int main(int argc, char *argv[]) {
    if (argc != 2) {
        fprintf(stderr, "Usage: %s <number of signals to send>\n", argv[0]);
        exit(EXIT_FAILURE);
    }

    // Parse the argument to get the number of signals to send
    long num_signal_to_send = strtol(argv[1], NULL, 10);
    if (num_signal_to_send <= 0) {
        fprintf(stderr, "Invalid number of signals to send\n");
        exit(EXIT_FAILURE);
    }

    printf("number of signals to send: %ld\n", num_signal_to_send);

    struct sigaction action;
    memset(&action, 0, sizeof(action)); // Initialize the sigaction

    switch (other_process_pid = fork()) {
    case -1:
        perror("fork failed");
        exit(EXIT_FAILURE);

    case 0: // Child process (receiver)
        other_process_pid = getppid(); // Note: PID is now parent process (sender)!

        long num_signal_received = 0;

        // Set up handlers
        set_signal(action, SIGUSR1, child_signal_handler);
        set_signal(action, SIGINT, child_sigint_handler);

        while (1) {
            pause();
            child_handle_pending_signals(&num_signal_received);
        }
        break;

    default: // Parent process (sender)
        // other_process_pid = child pid
        long num_acks_received = 0;

        // Set up handlers
        set_signal(action, SIGUSR1, parent_ack_handler);
        set_signal(action, SIGALRM, parent_alarm_handler);

        // send back remaining signals after 1s
        // if sender doesn't receive all acks using alarm
        alarm(1);

        while (1) {
            pause();
            parent_handle_pending_signals(&num_acks_received, num_signal_to_send);
        }
        break;
    }

    return EXIT_SUCCESS;
}
