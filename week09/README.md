# Week 9: System V IPC

**Make chatting program using message queues**
- Program gets user and receiver ID via STDIN when it starts.
- Users can receive messages while entering their message via fork.
- When the user receives a regular message from another user, print out the message.
- Once it reads the message, send back an ack message with read time to the other user.
- There should be no wait time between normal message and ack message (add `IPC_NOWAIT` flags to `msgsnd`/`msgrcv`).
- Guaranteed to have two users running the program at the same time (i.e., cases where there is only one user are ignored) with only one user typing at a given time.

**Print Format**
- `User $RCV_ID:\t$USER_MSG`: regular message
- `User $RCV_ID read message at $READ_TIME`: ack message
- Use `localtime` function + `strftime(time.h)` to match `$READ_TIME` format
