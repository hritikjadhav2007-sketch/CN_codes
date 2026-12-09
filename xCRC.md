# Cyclic Redundancy Check (CRC) -- TCP Client and Server

## 1. Aim

To implement CRC error detection using modulo-2 (XOR) division. The
client calculates a CRC remainder using a fixed generator key, appends
that remainder to the original data, and sends the resulting codeword to
the server. The server divides the received codeword by the same key and
checks whether the remainder is all zeros.

## 2. Files

-   `crc_client.c` -- validates the input bit stream, calculates the CRC
    remainder, creates the transmitted codeword, and sends it.
-   `crc_server.c` -- receives the codeword, recalculates the remainder,
    and reports whether an error is detected.

Both programs use TCP port `8080`. The client connects to `127.0.0.1`;
the server binds to `INADDR_ANY`.

## 3. CRC concept

CRC is an error-detection technique. The sender and receiver use the
same generator key.

This source uses:

`key = 1101`

The key length is 4 bits, so the sender appends:

`key length - 1 = 3` zeros

to the original data before division.

The sender performs modulo-2 division. In modulo-2 arithmetic,
subtraction is performed using XOR:

    Bit A   Bit B   A XOR B
  ------- ------- ---------
        0       0         0
        0       1         1
        1       0         1
        1       1         0

The resulting 3-bit remainder is appended to the original data to form
the transmitted codeword.

## 4. Algorithm

### Client algorithm

1.  Read the input data stream.
2.  Check that every character is either `0` or `1`.
3.  Set the generator key to `1101`.
4.  Copy the original data into an appended-data buffer.
5.  Append three zeros to the original data.
6.  Divide the appended data by the key using XOR division.
7.  Extract the last three bits as the CRC remainder.
8.  Append the remainder to the original data.
9.  Display the key, original data, appended data, remainder, and
    transmitted data.
10. Create a TCP socket and connect to the server on port `8080`.
11. Send the transmitted codeword including its null terminator.
12. Close the socket.

### Server algorithm

1.  Create a TCP server socket.
2.  Bind to port `8080` and listen.
3.  Accept a client connection.
4.  Receive the transmitted codeword.
5.  Set the generator key to `1101`.
6.  Divide the received codeword by the key using XOR division.
7.  Display the received data and calculated remainder.
8.  If every remainder bit is zero, display `NO ERROR DETECTED`.
9.  Otherwise, display `ERROR DETECTED IN DATA`.
10. Close both sockets.

## 5. Logic explanation

### A. Appending zeros

The key is `1101`, whose length is 4. Therefore, the client appends 3
zeros to the original data.

If the original data is:

`1011`

the appended data becomes:

`1011000`

### B. XOR division

The `divide()` function copies the input into a temporary array. It
scans from left to right. Whenever the current bit is `1`, it XORs the
key with the corresponding group of bits.

The XOR operation is implemented as:

`(temp[i + j] == key[j]) ? '0' : '1'`

-   Equal bits produce `0`.
-   Different bits produce `1`.

After the division loop, the last `key_len - 1` bits are copied into the
remainder.

### C. Creating the codeword

The client joins the original data and the calculated remainder:

`transmitted = original data + CRC remainder`

The original data is sent with the remainder appended. The zero-extended
data used for division is not itself transmitted.

### D. Receiver verification

The server divides the received codeword by the same key. If the
received codeword is valid according to this CRC calculation, the
remainder should be all zeros.

The server checks each remainder character. If it finds any bit other
than `0`, it marks an error as detected.

**Important:** CRC is an error-detection method, not an error-correction
method. This program reports whether the check remainder is zero; it
does not repair corrupted data.

## 6. Code explanation

### Shared function: `divide()`

Both client and server contain the same division function.

  ---------------------------------------------------------------------------------
  Code / statement                              Explanation
  --------------------------------------------- -----------------------------------
  `strlen(data)`                                Finds the length of the bit string.

  `strlen(key)`                                 Finds the generator-key length.

  `char temp[100]`                              Creates a temporary working copy.

  `strcpy(temp, data)`                          Copies the input into the temporary
                                                array.

  `for (i = 0; i <= data_len - key_len; i++)`   Scans positions where the key can
                                                be applied.

  `if (temp[i] == '1')`                         Performs XOR only when the current
                                                leading bit is 1.

  Inner `for` loop                              XORs each key bit with the
                                                corresponding temporary bit.

  Ternary comparison                            Produces `'0'` for equal bits and
                                                `'1'` for different bits.

  `strncpy(...)`                                Copies the final `key_len - 1` bits
                                                into the remainder.

  `remainder[key_len - 1] = '\0'`               Terminates the remainder as a C
                                                string.
  ---------------------------------------------------------------------------------

### Client: `crc_client.c`

  -------------------------------------------------------------------------------
  Code / statement                            Explanation
  ------------------------------------------- -----------------------------------
  `char key[] = "1101"`                       Defines the generator key.

  `scanf("%s", data)`                         Reads the data stream.

  Validation loop                             Rejects any character other than
                                              `0` or `1`.

  `strlen(data)`                              Gets the original data length.

  `strcpy(appended, data)`                    Copies original data into the
                                              buffer used for division.

  Loop appending zeros                        Adds three zero bits.

  `divide(appended, key, remainder)`          Calculates the CRC remainder.

  `strcpy(transmitted, data)`                 Starts the codeword with original
                                              data.

  `strcat(transmitted, remainder)`            Appends the CRC remainder.

  `socket(AF_INET, SOCK_STREAM, 0)`           Creates an IPv4 TCP socket.

  `htons(PORT)`                               Sets the server port in network
                                              byte order.

  `inet_addr("127.0.0.1")`                    Uses the local machine as the
                                              server.

  `connect(...)`                              Connects to the server.

  `send(..., strlen(transmitted) + 1, ...)`   Sends the codeword and its null
                                              terminator.

  `close(sock)`                               Closes the client socket.
  -------------------------------------------------------------------------------

### Server: `crc_server.c`

  ----------------------------------------------------------------------------------
  Code / statement                               Explanation
  ---------------------------------------------- -----------------------------------
  `char key[] = "1101"`                          Uses the same generator key as the
                                                 client.

  `socket(...)`                                  Creates the server socket.

  `INADDR_ANY`                                   Allows connections on local
                                                 interfaces.

  `bind(...)`                                    Binds to port `8080`.

  `listen(server_fd, 5)`                         Waits for incoming connections.

  `accept(...)`                                  Accepts the client.

  `recv(..., received, sizeof(received), ...)`   Receives the transmitted codeword.

  `divide(received, key, remainder)`             Checks the codeword using XOR
                                                 division.

  Remainder-check loop                           Searches for any remainder bit
                                                 other than zero.

  `error == 0`                                   Means the remainder contains only
                                                 zeros.

  `close(...)`                                   Closes the connected and listening
                                                 sockets.
  ----------------------------------------------------------------------------------

## 7. Communication flow

1.  Start the CRC server.
2.  Start the CRC client.
3.  Enter a binary data stream at the client.
4.  Client validates the input.
5.  Client appends three zeros and performs XOR division using `1101`.
6.  Client appends the remainder to the original data.
7.  Client connects to the server and sends the codeword.
8.  Server receives the codeword and divides it by `1101`.
9.  Server checks the resulting remainder.
10. Server prints either `NO ERROR DETECTED` or
    `ERROR DETECTED IN DATA`.

## 8. Example dry run

Use original data:

`1011`

Generator key:

`1101`

Append three zeros:

`1011000`

Modulo-2 division by `1101` produces a 3-bit remainder. The client
appends that remainder to `1011` and sends the resulting codeword.

At the receiver, dividing the complete codeword by `1101` should
produce:

`000`

The exact remainder and codeword are printed by the program at runtime.

## 9. Expected output format (illustrative)

Client:

``` text
Enter data stream: 1011

----- CRC SENDER -----
Key             : 1101
Original Data   : 1011
Appended Data   : 1011000
CRC Remainder   : <calculated 3-bit remainder>
Transmitted Data: <original data followed by remainder>

Data sent successfully to server.
```

Server:

``` text
Server waiting for connection...

----- CRC RECEIVER -----
Key             : 1101
Received Data   : <received codeword>
CRC Remainder   : 000
NO ERROR DETECTED
```

The placeholder for the remainder is intentionally shown as calculated
at runtime rather than guessing a value.

## 10. Compilation and execution

Compile:

``` bash
gcc crc_server.c -o crc_server
gcc crc_client.c -o crc_client
```

Use two terminals.

Terminal 1:

``` bash
./crc_server
```

Terminal 2:

``` bash
./crc_client
```

Start the server first.

## 11. Important implementation notes

-   The sender uses fixed-size arrays (`data[100]`, `appended[100]`, and
    `transmitted[100]`) but does not limit the length read by
    `scanf("%s", data)`. Long input can overflow these arrays. Use a
    bounded input width and validate the maximum length.
-   The division function uses `temp[100]`; its input must fit in that
    buffer.
-   The server calls `recv()` once and does not check the returned byte
    count or explicitly ensure a null terminator was received. TCP may
    deliver fewer bytes than requested in one call. A robust
    implementation should receive until the full message is collected
    and validate termination.
-   The transmitted string includes its null terminator, which is why
    the client sends `strlen(transmitted) + 1`.
-   The client and server use the same hard-coded generator key. Both
    sides must use the same key for the check to work.
-   A zero remainder means no error was detected by this CRC check; it
    does not prove that corruption is impossible.

## 12. Important concepts to remember

-   CRC stands for Cyclic Redundancy Check.
-   The generator key is also called the divisor.
-   Modulo-2 subtraction is XOR.
-   A key of length `k` requires appending `k - 1` zeros before
    division.
-   The CRC remainder has `k - 1` bits.
-   The transmitted codeword is original data followed by the remainder.
-   A zero remainder at the receiver means no error was detected.

## 13. Memory trick

**Append zeros → XOR divide → Get remainder → Append remainder → Send →
Divide again → Check zero.**
