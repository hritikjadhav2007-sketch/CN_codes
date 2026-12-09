# Byte Count Framing -- TCP Client and Server

## 1. Aim

To demonstrate byte-count framing in a computer network. The sender
places the length of each frame before its data, creating a stream that
allows the receiver to identify where each frame ends.

## 2. Files

-   `count_client.c` -- reads frame data, creates a byte-count stream,
    and sends it to the server.
-   `count_server.c` -- receives the stream, reads each count byte, and
    displays the framed and original data.

Both programs use TCP port `8081`. The client connects to `127.0.0.1`;
the server listens on all local interfaces.

## 3. Byte count framing concept

In byte-count framing, each frame begins with a count field that tells
the receiver how many data bytes belong to that frame.

For example, if the data frames are:

-   `CAT` -- 3 characters
-   `DOG` -- 3 characters

The sender creates this stream:

`3CAT3DOG`

In the actual program, each count is stored as one byte, followed by the
data bytes. The count is a numeric byte, not the printable character
`'3'`.

## 4. Algorithm

### Client algorithm

1.  Create a TCP socket.
2.  Set the server address to `127.0.0.1` and port `8081`.
3.  Connect to the server.
4.  Read the number of frames.
5.  Validate that the number is between 1 and `MAX_FRAMES` (20).
6.  Read the data for each frame.
7.  For each frame:
    -   Find its length using `strlen()`.
    -   Store the length as one byte in the stream.
    -   Copy each data character after the count byte.
    -   Display the count followed by the data.
8.  Send the frame count.
9.  Send the total stream length.
10. Send the byte-count stream.
11. Close the socket.

### Server algorithm

1.  Create a TCP socket.
2.  Enable address reuse.
3.  Set the server address and port `8081`.
4.  Bind and listen.
5.  Accept a client connection.
6.  Receive the number of frames and stream length.
7.  Validate that the stream length is within the server buffer
    capacity.
8.  Receive the byte-count stream.
9.  Set the reading position to zero.
10. For each frame:
    -   Read one byte as the frame's data count.
    -   Print the count.
    -   Print the following number of data bytes.
11. Reset the position and print only the original data bytes.
12. Close both sockets.

## 5. Logic explanation

### Sender-side stream construction

The client stores input frames in:

`char data[MAX_FRAMES][MAX_DATA];`

The stream is stored in:

`unsigned char stream[MAX_STREAM];`

For each frame, the client calculates:

`count = strlen(data[i])`

It places the count into the stream:

`stream[pos++] = count`

Then it copies the frame characters one by one:

`stream[pos++] = data[i][j]`

The `pos` variable tracks the next free position in the stream. At the
end, `pos` is the total number of bytes in the constructed stream.

### Receiver-side stream parsing

The receiver starts with `pos = 0`. For every frame:

1.  Read the count byte: `count = stream[pos++]`.
2.  Print that count.
3.  Print exactly `count` bytes.
4.  Move to the next frame, where the next count byte is located.

The receiver repeats this for `frameCount` frames.

### Why the frame count is also sent

The stream contains the individual frame lengths, but the server also
receives `frameCount`. It uses this value to know how many frame records
to parse.

## 6. Code explanation

### Client: `count_client.c`

  -----------------------------------------------------------------------
  Code / statement                    Explanation
  ----------------------------------- -----------------------------------
  `#include <stdio.h>`                Provides input/output functions.

  `#include <string.h>`               Provides `strlen()`.

  `#include <unistd.h>`               Provides `close()`.

  `#include <arpa/inet.h>`            Provides IPv4 socket address
                                      functions.

  `#include <stdint.h>`               Provides fixed-width integer types
                                      such as `int32_t`.

  `PORT 8081`                         Sets the server port.

  `MAX_FRAMES 20`                     Allows at most 20 frames.

  `MAX_DATA 50`                       Allocates 50 bytes per frame.

  `MAX_STREAM 2048`                   Allocates the byte stream buffer.

  `socket(AF_INET, SOCK_STREAM, 0)`   Creates an IPv4 TCP socket.

  `serverAddr.sin_family = AF_INET`   Selects IPv4.

  `htons(PORT)`                       Converts the port to network byte
                                      order.

  `inet_addr("127.0.0.1")`            Sets the server to the local
                                      machine.

  `connect(...)`                      Connects to the server.

  `scanf("%d", &n)`                   Reads the number of frames.

  `if (n < 1 || n > MAX_FRAMES)`      Validates the frame count.

  `scanf("%49s", data[i])`            Reads one whitespace-free frame
                                      string with a size limit.

  `strlen(data[i])`                   Gets the number of characters in a
                                      frame.

  `stream[pos++] = count`             Adds the frame length as one byte.

  `stream[pos++] = data[i][j]`        Adds each data character.

  `int32_t frameCount = n`            Stores the number of frames in a
                                      fixed-width integer.

  `int32_t streamLength = pos`        Stores the number of bytes in the
                                      constructed stream.

  `send(...)`                         Sends frame count, stream length,
                                      and stream data.

  `close(clientSocket)`               Closes the client socket.
  -----------------------------------------------------------------------

### Server: `count_server.c`

  --------------------------------------------------------------------------------------
  Code / statement                                   Explanation
  -------------------------------------------------- -----------------------------------
  `socket(AF_INET, SOCK_STREAM, 0)`                  Creates a TCP server socket.

  `setsockopt(... SO_REUSEADDR ...)`                 Requests reuse of the local
                                                     address.

  `INADDR_ANY`                                       Allows connections through any
                                                     local interface.

  `bind(...)`                                        Binds the socket to port `8081`.

  `listen(serverSocket, 5)`                          Waits for client connections.

  `accept(...)`                                      Accepts a client connection.

  `recv(..., &frameCount, ...)`                      Receives the number of frames.

  `recv(..., &streamLength, ...)`                    Receives the stream length.

  `streamLength <= 0 || streamLength > MAX_STREAM`   Checks the declared stream length.

  `recv(..., stream, streamLength, ...)`             Receives the encoded stream.

  `int pos = 0`                                      Starts reading at the first byte.

  `int count = stream[pos++]`                        Reads the frame's length byte.

  `putchar(stream[pos++])`                           Prints one data character and
                                                     advances the position.

  `pos = 0`                                          Resets parsing to the start of the
                                                     stream.

  Second parsing loop                                Prints the data characters without
                                                     the count bytes.

  `close(...)`                                       Closes the client and server
                                                     sockets.
  --------------------------------------------------------------------------------------

## 7. Communication flow

1.  Start the server; it binds to port `8081` and waits.
2.  Start the client and connect to the server.
3.  Enter the number of frames and each frame's data.
4.  The client builds a stream containing a count byte before every
    frame.
5.  The client sends the frame count, stream length, and stream bytes.
6.  The server receives the metadata and stream.
7.  The server uses the count bytes to separate the frames.
8.  The server prints the framed representation and the original data.
9.  Both programs close their sockets.

## 8. Example dry run

Input:

-   Number of frames: `3`
-   Frame 1: `CAT`
-   Frame 2: `DOG`
-   Frame 3: `HI`

Lengths:

-   `CAT` has 3 bytes.
-   `DOG` has 3 bytes.
-   `HI` has 2 bytes.

Logical byte-count stream:

`[3] C A T [3] D O G [2] H I`

Total stream length:

`1 + 3 + 1 + 3 + 1 + 2 = 11 bytes`

The brackets above indicate numeric count bytes; the actual stream
stores the numeric values 3, 3, and 2.

Receiver parsing:

    Frame   Count byte Data
  ------- ------------ ------
        1            3 CAT
        2            3 DOG
        3            2 HI

## 9. Expected output (illustrative)

Client:

``` text
Connected to server.
Enter number of frames: 3
Enter data for frame 1: CAT
Enter data for frame 2: DOG
Enter data for frame 3: HI

--- Sender Side ---
Frames: [3CAT3DOG2HI]
Data sent to server.
```

Server:

``` text
Byte Count Server waiting...
Client connected.

--- Receiver Side ---
Received frames: [3CAT3DOG2HI]
Original data: [CATDOGHI]
```

## 10. Compilation and execution

Compile:

``` bash
gcc count_server.c -o count_server
gcc count_client.c -o count_client
```

Use two terminals.

Terminal 1:

``` bash
./count_server
```

Terminal 2:

``` bash
./count_client
```

Start the server first.

## 11. Important implementation notes

-   `scanf("%49s", ...)` reads a word, not a string containing spaces. A
    frame such as `HELLO WORLD` will be read as two separate inputs.
-   The sender's `send()` calls and the server's `recv()` calls do not
    loop until all requested bytes are transferred. TCP is a byte
    stream, so a single `recv()` may return fewer bytes than requested.
    A robust implementation should use helper functions to send and
    receive complete fixed-size fields and the full declared stream.
-   The server validates `streamLength`, but the uploaded code does not
    fully validate `frameCount` or check that every count byte and its
    data fit inside the received stream before parsing.
-   The program sends native `int32_t` values directly. For
    communication between machines with different byte orders, convert
    integer metadata to and from network byte order.
-   `MAX_DATA` is 50, but `%49s` allows at most 49 input characters plus
    the terminating null byte.

## 12. Important concepts to remember

-   Framing divides a continuous stream of data into identifiable
    frames.
-   Byte count framing puts the length before each frame.
-   The count field tells the receiver how many data bytes to read.
-   `strlen()` calculates the string length, excluding the null
    terminator.
-   `unsigned char` is suitable for storing a one-byte count.
-   `pos` is the index used to construct and parse the stream.
-   TCP preserves byte order, but it does not preserve application
    message boundaries.

## 13. Memory trick

**Read frames → Count each frame → Store count → Store data → Send
stream → Read count → Read data.**

Remember: **Count first, then content.**
