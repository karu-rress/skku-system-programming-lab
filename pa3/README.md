# PA3

**Design and implement a reservation server that supports many clients.**
- Server handles the reservation procedure for each client.
- Client allows users to manage seats by sending a query, containing the user's desired action, to the server.

**User**
- Identified with a username string.
- There can be a maximum of 10,000 users.
- A user can only use one client.
  - If User 1 is currently logged in through a client, other attempts to log in as User 1 from another client will be rejected.
- A client can only accommodate one user.
  - The client can only send queries of user 1 until user 1 successfully logs out.
- A user associated with a client is called an active user.
- A client associated with a user is an active client.

**Server**
- The server manages 100 seats in total (range: 1~100).
- Each seat should be managed by the server using at least one synchronization mechanism and one synchronization variable.
- To lessen the burden on your system, the server uses `NUM_CORES` of threads.
  - However, the number of active users can be larger than the number of threads.
  - Each thread will poll its own set of clients.
  - When a new client connects, its associated socket will be polled by the thread with the fewest number of clients.
  - This means when 4 users connect to a server with 4 cores, there should be 4 threads competing for the seats, requiring synchronization.
- Server should check if the user is logged in when the user attempts to book a seat.
- Server should send a response, containing the response code and the data, to the client after it receives a query from the client.
- If the server receives an action not known to the server, it should print `Invalid action received: ACTION`, where `ACTION` is the action given by the user.
- Server output does not matter.
- Running server: `./pa3_server port`

**Client**
- **File mode**: file is passed as a command-line argument.
  - This file contains one or more requests/queries.
  - When all the requests in the file are processed, the client terminates.
- **Interactive mode**: REPL
  - Client runs on infinite loop until the user enters `exit`.
- Running clinet: `./pa3_client ip_address port [file]`

**Sending Data**
- To send data with unknown length, we use TLV(type-length-value) or LTV(length-type-value).
- Safest way to do this is
  - Client sends type, length(s), and value(s) individually.
  - Server receives the type and the length individually.
  - Server can then receive the value(s) as the length is already known.
  - Use `safe_write`/`safe_read` instead of `write`/`read`
- Type of response data is a sequence of bytes (`uint8_t[]`), which can be safely casted using `memcpy`.

**Synchronization**
- Each thread should handle its own set of clients.
- Clients may request the same seat at the same time.
  - To prevent races, seat operations (reading/modifying seat fields) must be protected by a mutex.
- Same goes for `User` and `Users` structures.
- To avoid deadlock, always lock in the same order (e.g., user-array lock -> user lock -> seat lock).
- Mutex for poll set should not be held during socket read/write.

## Actions

**Actions (Client)**
- There are seven types of actions.

| Action ID | Enum Name | Description | Data Field |
|---|---|---|---|
| 0 | TERMINATION | Terminates the connection between the client and the server | N/A |
| 1 | LOGIN | Attempt to log in | Password |
| 2 | BOOK | Attempt to book a seat | Seat number |
| 3 | CONFIRM_BOOKING | Check the number of seats booked by the user |
| 4 | CANCEL_BOOKING | Cancel the user’s booking if the user has booked a seat | Seat number |
| 5 | LOGOUT | Log out | N/A (no data passed) |
| 6 | QUERY | Get details regarding a seat | Seat number |

**Actions (Server)**
- Server returns a response code, which is an enum value referring to the error (0 on success).
- If action ID is not in the range of $[1, 6]$, return `-1`.
  - Server should not receive termination(0) action.

| Action ID | Name | Data Value |
|---|---|---|
| 1 | Log in | N/A |
| 2 | Book | The booked seat number (e.g. 3) |
| 3 | Confirm booking | List of available/booked seat numbers (e.g. 3,4,5,6) |
| 4 | Cancel booking | The canceled seat number (e.g. 3) |
| 5 | Log out | N/A |
| 6 | Query | Query struct |

**Actions (Print format)**
- On the client, print to stdout on success and to stderr on failure.
- `ERROR_MSG` can be found in the Errors section.

| Action ID | Name | On success | On failure |
|---|---|---|---|
| 0 | Termination | Connection terminated. | [Refer to below] |
| 1 | Log in | User `USER` logged in successfully. | [Refer to below] |
| 2 | Book | Seat `SEAT_NUMBER` was booked successfully by user `USER`! | [Refer to below] |
| 3 | Confirm booking | [Refer to below] | [Refer to below] |
| 4 | Cancel booking | Booking for seat `SEAT_NUMBER` was canceled successfully by user `USER`! | [Refer to below] |
| 5 | Log out | User `USER` logged out successfully. | [Refer to below] |
| 6 | Query | Seat `SEAT_NUMBER` was booked `n` times and cancelled `n` times! | [Refer to below] |
| <Other> | Unknown action | - | Invalid action received! |

**Action 0: Termination**
- Termination: Terminates connection and client
- Despite being an action, the client does not send a termination request to the server.
  - If the server somehow receives this request (i.e., wrong implementation), the server should return -1 and the client should print `Invalid action received: 0`.
- If a user is currently logged in, send a logout request and then print the output of the logout response in the format described in the logout slide.
- The client closes the connected socket and the server must handle the closed connection accordingly (remove it from poll set, etc.).
- In **file mode**, the client automatically terminates once all actions have been performed.
- In **interactive mode**, the user must enter `exit` to terminate the client.

**Action 1: Login**
- Login: assign user as client's active user
- Query format: `login username password`
- Request Data: variable-length password.
- Response Data: N/A.
- A user who has executed this action successfully is referred to as an active user.
- A client associated with an active user is referred to as an active client.
- Action makes the requested user the client’s active user if successful.
- Users and their associated passwords will be stored in memory (restarting the server wipes user data).
- If user is not in the array, register the user by adding the user to the array along with their hashed password and set the `logged_in` to `true`.
- If user is in the array, compare the passwords and allow the user to log in if they are identical.
- Storing passwords in plaintext is a bad habit, so the password will be hashed before storing it in the array.
- If the user is new, add the user with the username and hased password to the suers array.
- If the user exists, find the user ID (i.d., index) in the users array and get the user object.
- Compare the two passwords and returns a boolean value (`true` if the password is correct, and `false` otherwise).

| Response code | Error Message | Description |
|---|---|---|
| SUCCESS | User `USER` logged in successfully! | user logged in successfully |
| ACTIVE_USER | User `USER` is already logged in! | an active user attempts to log in when already logged in on another client |
| ACTIVE_CLIENT | Client is already serving user `USER`! | any user, including the active user, tries to log in on an active client |
| INCORRECT_PASSWORD | User `USER` provided incorrect password! | a registered user attempts to log in with the wrong password |
| NO_PASSWORD | User `USER` did not provide a password! | there is no data in the data field |

**Action 2: Book**
- Book: Books seat for the user
- Query format: `book seat_number`
- Seat numbers has to be between 1 and 100.
- Request data: booked seat number
- Response data: N/A

| Response code | Error Message | Description |
|---|---|---|
| SUCCESS | Seat `SEAT_NUMBER` was booked successfully by user `USER`! | user booked seat successfully |
| USER_NOT_LOGGED_IN | User `USER`* is not logged in! | user attempts to book when it is not the active user in the client |
| SEAT_UNAVAILABLE | Seat `SEAT_NUMBER` is unavailable for booking! | seat requested by the active user is already booked by another user (including the user) |
| SEAT_OUT_OF_RANGE | Seat `SEAT_NUMBER` is out of range [1,100]! | seat number is out of the range (includes errors due to non-numeric data). |
| NO_DATA | Please enter a seat number to book! | there is no data in the data field |
Note: `*` - If `USER` is not known, it is not printed.

**Action 3: Confirm booking**
- Confirm booking: Check available/booked seats
- Query format: `confirm-booking available/booked`
- Request data: `available` or `booked`
- Response data: array of available/booked seats
- Client must print the booked seats in ascending order.

| Response code | Error Message | Description |
|---|---|---|
| SUCCESS | Available seats: seat0, seat1, seat2 | seats the user can book |
| SUCCESS | Booked seats by user `USER`: seat0, seat1, seat2 seats the user has booked | seats the user has booked |
| USER_NOT_LOGGED_IN | User `USER`* is not logged in! | user attempts to confirm booking when it is not the active user in the client |
| INVALID_DATA | Invalid data provided for booking confirmation! | user passed data that is not `available` or `booked`. |
| NO_DATA | Please enter 'available' or 'booked' for booking confirmation! | there is no data in the data field |

**Action 4: Cancel booking**
- Cancel booking: Removes specified seat from user's booked seats
- Query format: `cancel-booking seatnumber`
- Seat numbers has to be between 1 and 100.
- Request data: the canceled seat number
- Response data: N/A

| Response code | Error Message | Description |
|---|---|---|
| SUCCESS | Booking for seat `SEAT_NUMBER` was canceled successfully by user `USER`! | booking was canceled successfully |
| USER_NOT_LOGGED_IN | User `USER`* is not logged in! | user attempts to cancel booking when it is not the active user in the client |
| SEAT_NOT_BOOKED_BY_USER | Seat `SEAT_NUMBER` was not booked by user `USER`! | seat was not booked by the user |
| SEAT_OUT_OF_RANGE | Seat `SEAT_NUMBER` is out of range [1,100]! | seat number is out of the range (includes errors due to non-numeric data). |
| NO_DATA | Please enter a seat number to cancel booking! | there is no data in the data field |

**Action 5: Log out**
- Log out: Logs the user out
- Query format: `logout`
- Request data: N/A
- Response data: N/A
- Removes the user's status as active user in the client. Also sets the user as inactive in the server.

| Response code | Error Message | Description |
|---|---|---|
| SUCCESS | User `USER` logged out successfully! | user logged out successfully |
| USER_NOT_FOUND | User `USER` not found! | user has not registered yet |
| USER_NOT_LOGGED_IN | User `USER`* is not logged in! | user attempts to log out when it has not logged in yet |

**Action 6: Query**
- Query: Prints information regarding a seat
- Query format: `query seatnumber`
- Request data: seat number
- Response data: `SeatStats` struct

| Response code | Error Message | Description |
|---|---|---|
| SUCCESS | Seat `SEAT_NUMBER` was booked `n` times and canceled `n` times! | Seat was queried successfully. |
| SEAT_OUT_OF_RANGE | Seat `SEAT_NUMBER` is out of range [1,100]! | seat number is out of the range (includes errors due to non-numeric data). |
| NO_DATA | Please enter a seat number to query! | there is no data in the data field |
