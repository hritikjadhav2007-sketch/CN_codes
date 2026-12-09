# Bit Stuffing -- TCP Client and Server

## 1. Aim

To demonstrate bit stuffing and bit destuffing. The sender inserts a `0`
after every sequence of five consecutive `1` bits in the data. The
receiver removes the inserted `0` bits to recover the original data.

## 2. Files

-   `bit_client.c` -- reads binary frames, performs bit stuffing, adds
    frame delimiters, and sends each frame to the server.
-   `bit_server.c` -- receives each frame, checks the start and end
    flags, removes stuffed bits, and displays the original data.

Both programs use TCP port `8080`. The client connects to `127.0.0.1`;
the server listens on all local interfaces.

## 3. Bit stuffing concept

In bit-oriented framing, a special bit pattern can be used as a frame
delimiter. Data may accidentally contain the same pattern. Bit stuffing
prevents the data from being confused with a delimiter.

This program uses the rule:

**After five consecutive `1` bits in the data, insert a `0`.**

The receiver detects five consecutive `1` bits and skips the next
stuffed bit.

Example:

Original data: `111110`

Stuffed data: `1111100`

The inserted `0` is the extra bit after the five consecutive ones; the
final `0` is part of the original data.

The uploaded program adds the frame flags `01111110` at the beginning
and end of each transmitted frame.

## 4. Algorithm

### Client algorithm

1.  Create a TCP socket and connect to `127.0.0.1:8080`.
2.  Read the number of frames and validate it is between 1 and 20.
3.  Send the frame count to the server.
4.  For each frame:
    -   Read a binary string.
    -   Ensure its length is non-zero and it contains only `0` and `1`.
    -   Apply bit stuffing: insert `0` after every five consecutive `1`
        bits.
    -   Print original and stuffed data.
    -   Add `01111110` at the start and end.
    -   Calculate the transmitted frame length.
    -   Send the frame length followed by the frame bytes.
5.  Close the socket.

### Server algorithm

1.  Create a TCP socket.
2.  Bind to port `8080`, listen, and accept a client.
3.  Receive and validate the number of frames.
4.  For each frame:
    -   Receive and validate its length.
    -   Receive the frame bytes.
    -   Add a null terminator.
    -   Check that the start and end flags are `01111110`.
    -   Extract the payload between the flags.
    -   Perform bit destuffing.
    -   Print the received frame, stuffed payload, and original data.
5.  Close the sockets.

## 5. Logic explanation

### A. Sender: `bitStuff()`

The function uses:

-   `i` -- index through original data.
-   `j` -- index into stuffed output.
-   `count` -- number of consecutive `1` bits seen.

For each input bit:

1.  Copy the bit into the stuffed output.
2.  If it is `1`, increment `count`.
3.  If `count` becomes 5, insert an extra `0` and reset `count` to zero.
4.  If the input bit is `0`, reset `count` to zero.
5.  Add the null terminator at the end.

### B. Receiver: `bitDestuff()`

The receiver copies bits into the output while tracking consecutive
ones.

1.  Copy the current stuffed bit.
2.  If it is `1`, increment the counter.
3.  When the counter reaches 5, advance the input index once more to
    skip the inserted stuffed bit, then reset the counter.
4.  If the bit is `0`, reset the counter.
5.  Terminate the recovered string.

The source skips the bit after five consecutive ones without checking
that the skipped bit is actually `0`.

### C. Frame delimiters

The client adds:

-   Start flag: `01111110`
-   End flag: `01111110`

The server checks both ends using `strncmp()`. If either flag is
missing, it reports an invalid frame and moves to the next frame.

### D. Frame length

The client sends an integer `frameLen` before each frame. This is used
by the receiver to know how many bytes belong to the current frame over
TCP.

## 6. Code explanation

### Client: `bit_client.c`

  -----------------------------------------------------------------------
  Code / statement                    Explanation
  ----------------------------------- -----------------------------------
  `PORT 8080`                         TCP server port.

  `MAX_FRAMES 20`                     Maximum number of frames.

  `MAX_DATA 1024`                     Input data buffer size.

  `bitStuff(data, stuffed)`           Inserts a zero after five
                                      consecutive ones.

  `count = 0`                         Starts with no consecutive ones.

  `stuffed[j++] = data[i]`            Copies the current data bit.

  `if (data[i] == '1')`               Tracks consecutive ones.

  `if (count == 5)`                   Detects five consecutive ones.

  `stuffed[j++] = '0'`                Inserts the stuffed zero.

  `count = 0`                         Resets the consecutive-one counter
                                      after insertion.

  `socket(...)`                       Creates the TCP client socket.

  `connect(...)`                      Connects to the server.

  `scanf("%d", &numFrames)`           Reads the number of frames.

  `send(..., &countToSend, ...)`      Sends the frame count.

  Binary validation loop              Rejects characters other than `0`
                                      and `1`.

  `stuff(data, stuffed)`              Produces the stuffed payload.

  `strcpy(frame, FLAG)`               Starts the frame with the flag.

  `strcat(frame, stuffed)`            Adds stuffed data.

  `strcat(frame, FLAG)`               Adds the ending flag.

  `strlen(frame)`                     Calculates the frame length.

  `send(..., &frameLen, ...)`         Sends the frame length.

  `totalSent` loop                    Handles partial sends of the frame
                                      bytes.
  -----------------------------------------------------------------------

### Server: `bit_server.c`

  -----------------------------------------------------------------------
  Code / statement                    Explanation
  ----------------------------------- -----------------------------------
  `bitDestuff(stuffed, data)`         Removes inserted zero bits.

  `count`                             Tracks consecutive ones in the
                                      stuffed input.

  `data[j++] = stuffed[i]`            Copies a bit into the recovered
                                      data.

  `if (count == 5) i++`               Skips the stuffed bit after five
                                      ones.

  `socket(...)`                       Creates the server socket.

  `bind(...)`                         Binds to port `8080`.

  `listen(...)`                       Waits for a client.

  `accept(...)`                       Accepts the connection.

  `recv(..., &numFrames, ...)`        Receives and validates the frame
                                      count.

  `recv(..., &frameLen, ...)`         Receives the next frame length.

  `recv(..., frame, frameLen, ...)`   Receives the frame data.

  `frame[frameLen] = '\0'`            Adds a string terminator.

  `strncmp(..., FLAG, BYTE_SIZE)`     Checks the starting and ending
                                      flags.

  `payloadLen`                        Calculates the number of bits
                                      between the flags.

  `strncpy(payload, ...)`             Extracts the stuffed payload.

  `bitDestuff(payload, data)`         Recovers the original data.
  -----------------------------------------------------------------------

## 7. Communication flow

1.  Start the server.
2.  Start the client and enter the number of frames.
3.  Client sends the frame count.
4.  For each frame, client reads binary data and performs bit stuffing.
5.  Client surrounds the stuffed payload with `01111110` flags.
6.  Client sends the frame length and frame bytes.
7.  Server receives the frame and checks its flags.
8.  Server extracts the payload and removes stuffed zeros.
9.  Server prints the original data.
10. Both programs close their sockets.

## 8. Example dry run

Input data:

`1111101111110`

Process from left to right:

-   The first five consecutive ones cause an inserted zero.
-   The next original zero resets the counter.
-   The next five consecutive ones cause another inserted zero.
-   The final original zero remains part of the data.

Stuffed data:

`111110011111010`

Transmitted frame:

`01111110` + stuffed data + `01111110`

The receiver checks the flags, extracts the payload, skips the inserted
zeros, and reconstructs:

`1111101111110`

## 9. Expected output format (illustrative)

Client:

``` text
Connected to server.
Enter number of frames: 1

Enter binary data for frame 1: 1111101111110
Original data: 1111101111110
Stuffed data : 111110011111010

All frames sent successfully.
```

Server:

``` text
Server is waiting for a connection...
Client connected.
Number of frames: 1

--- Receiver: Frame 1 ---
Received frame: 01111110...01111110
Stuffed data   : 111110011111010
Original data  : 1111101111110
```

The dots in the received-frame line stand for the stuffed payload.

## 10. Compilation and execution

Compile:

``` bash
gcc bit_server.c -o bit_server
gcc bit_client.c -o bit_client
```

Use two terminals.

Terminal 1:

``` bash
./bit_server
```

Terminal 2:

``` bash
./bit_client
```

Start the server first.

## 11. Important implementation notes

-   The client validates that the input contains only binary characters
    and has a non-zero length.
-   The client sends the frame count and frame length using one `send()`
    call each. The server uses one `recv()` call for each of these
    fields and for the frame data. TCP may return fewer bytes than
    requested; robust code should loop until each complete field and
    frame has been received.
-   The server's destuffing function skips the bit after five
    consecutive ones without verifying that it is actually `0`. A
    stricter receiver should validate the stuffed bit.
-   The server checks the beginning and ending flags but does not
    separately validate that the payload is correctly stuffed.
-   The client uses a loop to ensure all frame bytes are sent, but its
    integer header sends are not similarly looped.
-   The `int32_t` frame length is sent in native byte order; portable
    network protocols should define byte order explicitly.

## 12. Important concepts to remember

-   Bit stuffing prevents data patterns from being mistaken for framing
    patterns.
-   Insert `0` after five consecutive `1` bits.
-   The receiver removes the inserted zero.
-   The flag in this program is `01111110`.
-   The frame is flag + stuffed payload + flag.
-   The length field helps delimit frames over TCP.

## 13. Memory trick

**Count ones → After five ones insert zero → Add flags → Send → Check
flags → Remove stuffed zero.**
