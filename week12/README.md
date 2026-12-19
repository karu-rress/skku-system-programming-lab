# Week 12: Concurrent Programming

**Make a chatting room using `poll()`**
- The clients should insert the user’s username.
- The client should be under an infinite loop with conditional exit (`/quit`).
- When a client sends a message, the server receives the message and sends it to the other clients.
- When a client joins or leaves the chatting room, server sends a message to other clients.
- Check if the `POLLIN` bit of `revents` is set for a specific fd to check if there is input (i.e., `fd_struct.revents & POLLIN`).
- Hint: `poll()` is needed on both the client and the server.
  - Client has to read stdin and socket at the same time.
- Timeout is not needed (e.g., `poll(fds, nfds, -1)`).
