# Byte Stuffing -- TCP Client and Server

## 1. Aim

To demonstrate byte stuffing using an escape byte. The sender divides
binary input into 8-bit groups, inserts an escape byte before any data
byte that matches the flag or escape pattern, and places a flag at the
beginning and end of each frame. The receiver removes the escape bytes
to recover the original data.

## 2. Files

-   `byte_client.c` -- reads binary data in complete 8-bit groups,
    performs byte stuffing, adds frame flags, and sends each frame.
-   `byte_server.c` -- receives framed data, validates the start and end
    flags, removes escape bytes, and displays the recovered data.

Both programs use TCP port `8082`. The client connects to `127.0.0.1`;
the server listens on all local interfaces.

## 3. Byte stuffing concept

Byte stuffing is a framing method that uses special byte patterns:

-   Flag: `01111110`
-   Escape: `11111110`

The flag marks the beginning and end of a frame.

If a data byte is equal to either the flag or escape pattern, the sender
inserts an escape byte before it. This prevents a data byte from being
confused with a control byte.

The receiver sees the escape byte and treats the following byte as data,
not as a framing control pattern.

**This source uses 8-character strings of `0` and `1` to represent one
byte.** It processes the input in groups of eight characters.

## 4. Algorithm

### Client algorithm

1.  Create a TCP socket and connect to port `8082`.
2.  Read and validate the number of frames (1 to 20).
3.  Send the number of frames to the server.
4.  For each frame:
    -   Read binary data.
    -   Check that its length is a multiple of 8.
    -   Check that every character is `0` or `1`.
    -   Divide the input into 8-bit groups.
    -   If a group equals the flag or escape pattern, add an escape
        pattern before it.
    -   Add the start and end flags around the stuffed payload.
    -   Display original data, stuffed data, and transmitted frame.
    -   Send the frame length, then send all frame bytes.
5.  Close the socket.

### Server algorithm

1.  Create a TCP socket.
2.  Bind to port `8082`, listen, and accept a client.
3.  Receive and validate the frame count.
4.  For each frame:
    -   Receive and validate the frame length.
    -   Receive the complete frame bytes.
    -   Add a null terminator.
    -   Check that the frame begins and ends with the flag.
    -   Extract the payload between the flags.
    -   Divide the payload into 8-bit groups.
    -   When a group is the escape pattern, skip it and copy the
        following group as data.
    -   Print the destuffed data.
5.  Close the sockets.

## 5. Logic explanation

### A. Sender: `stuff()`

The function processes the input in steps of eight characters:

`for (i = 0; i < len; i += BYTE_SIZE)`

For each group:

1.  Copy 8 bits into `byte`.
2.  Compare the group with `FLAG` and `ESC`.
3.  If it matches either special pattern, copy `ESC` into the output
    first.
4.  Copy the original group into the output.

Thus:

-   Ordinary data byte → copy once.
-   Flag data byte → copy ESC, then FLAG.
-   Escape data byte → copy ESC, then ESC.

### B. Receiver: `destuff()`

The receiver processes the stuffed payload in 8-bit groups.

1.  Read the next 8-bit group.
2.  If it is not `ESC`, copy it to the output.
3.  If it is `ESC`, advance to the following 8-bit group and copy that
    group as data.
4.  Continue until the payload is consumed.
5.  Add a null terminator.

The escape group is removed; the following byte is restored to the
original data.

### C. Frame construction

The client creates:

`FLAG + stuffed payload + FLAG`

where:

-   `FLAG = 01111110`
-   `ESC = 11111110`

The server checks both boundary flags before extracting the payload.

### D. Frame length over TCP

The client sends the frame length before the frame bytes. This provides
an application-level frame boundary because TCP is a byte stream and
does not preserve the boundaries of individual `send()` calls.

## 6. Code explanation

### Client: `byte_client.c`

  --------------------------------------------------------------------------
  Code / statement                       Explanation
  -------------------------------------- -----------------------------------
  `PORT 8082`                            Defines the server port.

  `BYTE_SIZE 8`                          Each byte is represented by 8
                                         binary characters.

  `MAX_FRAMES 20`                        Maximum frame count.

  `MAX_DATA 1024`                        Input buffer capacity.

  `FLAG "01111110"`                      Frame boundary pattern.

  `ESC "11111110"`                       Escape pattern.

  `stuff(data, stuffed)`                 Builds the escaped payload.

  `for (i += BYTE_SIZE)`                 Processes one 8-bit group per
                                         iteration.

  `strncpy(byte, data + i, BYTE_SIZE)`   Copies the current group.

  `strcmp(byte, FLAG)`                   Checks whether the data byte equals
                                         the flag.

  `strcmp(byte, ESC)`                    Checks whether the data byte equals
                                         the escape pattern.

  `strcpy(stuffed + j, ESC)`             Inserts the escape byte before a
                                         special data byte.

  `strcpy(stuffed + j, byte)`            Copies the original data byte.

  `socket(...)`                          Creates the client TCP socket.

  `connect(...)`                         Connects to the server.

  Frame-count validation                 Ensures the number of frames is
                                         from 1 through 20.

  `len % BYTE_SIZE != 0`                 Rejects input that is not a whole
                                         number of bytes.

  Binary validation loop                 Rejects characters other than `0`
                                         and `1`.

  `strcpy(frame, FLAG)`                  Adds the starting flag.

  `strcat(frame, stuffed)`               Adds the stuffed payload.

  `strcat(frame, FLAG)`                  Adds the ending flag.

  `frameLen = strlen(frame)`             Calculates frame length in
                                         characters.

  `send(..., &frameLen, ...)`            Sends the frame length.

  `totalSent` loop                       Ensures the complete frame is sent,
                                         handling partial sends.
  --------------------------------------------------------------------------

### Server: `byte_server.c`

  -----------------------------------------------------------------------------
  Code / statement                          Explanation
  ----------------------------------------- -----------------------------------
  `destuff(stuffed, data)`                  Removes escape bytes.

  `while (i + BYTE_SIZE <= len)`            Processes complete 8-bit groups.

  `strcmp(byte, ESC) == 0`                  Detects an escape group.

  `i += BYTE_SIZE`                          Skips the escape group.

  `strncpy(byte, stuffed + i, BYTE_SIZE)`   Reads the byte following the
                                            escape.

  `strcpy(data + j, byte)`                  Copies the restored data byte.

  `socket(...)`                             Creates the server socket.

  `bind(...)`                               Binds to port `8082`.

  `listen(...)`                             Waits for a client.

  `accept(...)`                             Accepts the connection.

  Frame-count `recv()`                      Receives and validates the number
                                            of frames.

  Frame-length `recv()`                     Receives the next frame length.

  Frame `recv()`                            Receives the frame bytes.

  `frame[frameLen] = '\0'`                  Terminates the received frame as a
                                            string.

  `strncmp(..., FLAG, BYTE_SIZE)`           Checks the start and end flags.

  `payloadLen`                              Calculates the payload length after
                                            removing both flags.

  `strncpy(payload, ...)`                   Copies the payload between the
                                            flags.

  `destuff(payload, data)`                  Removes escape bytes and recovers
                                            original data.
  -----------------------------------------------------------------------------

## 7. Communication flow

1.  Start the server; it listens on port `8082`.
2.  Start the client and enter the number of frames.
3.  Client sends the frame count.
4.  For each frame, client reads binary data and validates its length
    and contents.
5.  Client divides the data into 8-bit groups.
6.  Client inserts ESC before any group equal to FLAG or ESC.
7.  Client surrounds the stuffed payload with FLAG patterns.
8.  Client sends the frame length and frame bytes.
9.  Server receives the frame and validates both flags.
10. Server extracts the payload and removes escape bytes.
11. Server prints the original data.
12. Both programs close their sockets.

## 8. Example dry run

Consider one frame containing these three 8-bit groups:

-   `01010101` -- ordinary data.
-   `01111110` -- equal to the FLAG.
-   `11111110` -- equal to ESC.

Original data:

`010101010111111011111110`

After byte stuffing:

`01010101` + `11111110` + `01111110` + `11111110` + `11111110`

Explanation:

-   First byte is copied normally.
-   Before the FLAG data byte, an ESC is inserted.
-   Before the ESC data byte, another ESC is inserted.

Transmitted frame:

`01111110` + stuffed payload + `01111110`

The receiver removes the inserted ESC groups and recovers the original
three bytes.

## 9. Expected output format (illustrative)

Client:

``` text
Enter number of frames: 1

Enter binary data for Frame 1: 010101010111111011111110

--- Sender: Frame 1 ---
Original data : 010101010111111011111110
Stuffed data  : <payload with ESC inserted before special bytes>
Transmitted   : 01111110<stuffed payload>01111110
```

Server:

``` text
Byte Stuffing Server waiting...
Client connected.
Number of frames: 1

--- Receiver: Frame 1 ---
Received frame: <complete frame>
Stuffed payload: <payload>
Destuffed data : 010101010111111011111110
```

The angle-bracket descriptions are placeholders for the exact strings
printed by the program.

## 10. Compilation and execution

Compile:

``` bash
gcc byte_server.c -o byte_server
gcc byte_client.c -o byte_client
```

Use two terminals.

Terminal 1:

``` bash
./byte_server
```

Terminal 2:

``` bash
./byte_client
```

Start the server first.

## 11. Important implementation notes

-   The client requires each input frame length to be a multiple of 8
    and validates that all characters are binary.
-   The sender's `stuff()` function assumes input is grouped into
    complete bytes. The client enforces this before calling it.
-   The receiver removes ESC and copies the following byte, but it does
    not validate that a following byte exists or that the escaped byte
    is one of the two reserved patterns.
-   The server checks the start and end flags but does not verify that
    the payload contains only valid byte groups or that escape sequences
    are well-formed.
-   The server uses one `recv()` call for the frame count, frame length,
    and frame body. TCP may return fewer bytes than requested, so robust
    code should loop until each complete field and frame has been
    received.
-   The client loops to send all frame bytes, but its frame-count and
    frame-length integer sends are single calls.
-   The integer fields are sent in native byte order. For portable
    communication, convert them to a defined network byte order.
-   The server accepts only one client connection in this program.

## 12. Important concepts to remember

-   Byte stuffing uses an escape byte to protect reserved control bytes.
-   The flag pattern is `01111110`.
-   The escape pattern is `11111110`.
-   Input is processed in 8-bit groups.
-   ESC is inserted before a data byte equal to FLAG or ESC.
-   The receiver removes ESC and restores the following data byte.
-   A frame is FLAG + stuffed payload + FLAG.

## 13. Memory trick

**Split into bytes → Check special bytes → Add ESC before special byte →
Add FLAGs → Receive → Remove ESC → Recover data.**
