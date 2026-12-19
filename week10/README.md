# Week 10: Sockets

**Make a file transfer service**
- Use two shells: one running the server, the other running the client
- This client should be under an infinite loop with conditional exit(`quit`)
- When the name of the file is entered, the client reads the file and sends it to the server.
- The server saves the file name received from the client by appending "_copy".
- The file is a text file and does not have an extension.
- The size of the file is smaller than 200,000 bytes.
- The length of the file name is shorter than 50 bytes.
