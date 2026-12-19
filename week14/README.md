# Week 14: Daemon

**Create a thread-safe echo daemon**
- No need to implement client (use `nc localhost PORT_NUMBER`)
- When a client sends a message, the server receives the message and sends back the message to the client while logging the message.
  - Should log with INFO priority with the following format:
  - `Echoed N_BYTES bytes to client IP_ADDRESS:PORT_NUMBER`
- Create a systemd unit file that runs the executable as a daemon.
