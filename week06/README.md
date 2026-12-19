# Week 6: Signals

**Implement queued signal**
- **Sender** is the parent process
- **Receiver** is the child process
- The program receives the number of signals to send as a command-line argument (argv).
- Use `SIGUSR1`, `SIGALRM`, `SIGINT` signals

## Sender
- The sender sends a signal to the receiver and receives an acknowledgment from the receiver.
- The sender checks the number of sent signals and received acknowledgments.
- If the sender doesn’t receive all acks of sending signal, send back the remaining signals after 1 second.
  - **Do not use** `wait()` or `sleep()`; use `alarm()` function instead.
  - After handling `SIGALRM`, you must call `alarm(1)` again!
- If the number of signals sent and the number of acks received are the same, send `SIGINT` to receiver and terminate itself.

## Receiver
- The receiver receives a signal from the sender and sends an acknowledgment to the sender.
- If receiver receive `SIGINT`, the receiver prints how many signal it received and then terminates.
