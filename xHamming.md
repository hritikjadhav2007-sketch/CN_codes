# Hamming Code -- TCP Client and Server

## 1. Aim

To generate a Hamming code using even parity, optionally introduce a
one-bit error at a selected position, send the code to a TCP server, and
let the server detect and correct a single-bit error using the Hamming
syndrome.

## 2. Files

-   `hamming_client.c` -- reads data bits, calculates parity bits,
    builds the Hamming code, optionally flips one bit, and sends the
    code to the server.
-   `hamming_server.c` -- receives the code, recalculates parity checks,
    determines the error position, and flips the erroneous bit if a
    non-zero syndrome is found.

Both programs use TCP port `8080`. The client connects to `127.0.0.1`;
the server listens on all local interfaces.

## 3. Hamming code concept

Hamming code adds parity bits to data bits so that a receiver can
identify the position of a single-bit error.

Parity bits are placed at positions that are powers of two:

`1, 2, 4, 8, 16, ...`

The remaining positions hold the original data bits.

This source counts positions from **right to left**, beginning at
position 1. It uses **even parity**.

### Number of parity bits

If there are `m` data bits and `r` parity bits, the program finds the
smallest `r` satisfying:

`2^r >= m + r + 1`

The total Hamming code length is:

`total = m + r`

### Parity coverage

A parity bit at position `p` checks every position whose binary position
number contains the corresponding bit.

For example:

-   P1 (position 1) checks positions with the least significant binary
    bit set.
-   P2 (position 2) checks positions with the second binary bit set.
-   P4 (position 4) checks positions with the third binary bit set.
-   P8 (position 8) checks positions with the fourth binary bit set.

## 4. Algorithm

### Client algorithm

1.  Read the input data bits.
2.  Find the number of data bits `m`.
3.  Calculate the smallest number of parity bits `r` satisfying
    `2^r >= m + r + 1`.
4.  Calculate `total = m + r`.
5.  Initialize the Hamming array positions from 1 through `total` to
    `0`.
6.  Place data bits into positions that are not powers of two.
7.  Calculate each parity bit using even parity.
8.  Display the parity bits and generated Hamming code.
9.  Ask for an error position:
    -   `0` means no error.
    -   A valid positive position is flipped.
10. Create a TCP socket and connect to the server.
11. Send the total number of code bits.
12. Send the Hamming code bytes.
13. Close the socket.

### Server algorithm

1.  Create a TCP socket.
2.  Bind it to port `8080`, listen, and accept a client.
3.  Receive the total number of bits.
4.  Receive the Hamming code.
5.  Add a null terminator for printing and string handling.
6.  Calculate how many parity positions are required for the received
    total length.
7.  For each parity position:
    -   Count the `1` bits covered by that parity position, including
        the parity bit itself.
    -   If the count is odd, that parity check fails.
    -   Add the parity position to the error position.
8.  If the resulting error position is zero, report no error.
9.  Otherwise, flip the bit at the calculated position and print the
    corrected code.
10. Close the sockets.

## 5. Logic explanation

### A. Identify parity positions

The client checks whether a position is a power of two using:

`(pos & (pos - 1)) == 0`

If this expression is true, the position is reserved for a parity bit.
Otherwise, it receives a data bit.

### B. Place data bits

The source fills positions from `total` down to 1. It skips parity
positions and copies the input data bits into the other positions.

The comments and display order make clear that positions are numbered
from right to left.

### C. Calculate even parity

For each parity position:

1.  Examine all positions whose bitwise AND with the parity position is
    non-zero.
2.  Count the covered data bits that contain `'1'`, excluding the parity
    bit being calculated.
3.  If that count is even, set the parity bit to `0`.
4.  If that count is odd, set the parity bit to `1`.

This makes the total number of ones covered by that parity check even.

### D. Optional error injection

The client asks for an error position. If the position is between 1 and
`total`, it changes:

-   `0` to `1`, or
-   `1` to `0`.

This simulates a one-bit transmission error before the code is sent.

### E. Syndrome and error position

The server checks every parity group, this time including its parity
bit. For even parity:

-   An even number of ones gives check result 0.
-   An odd number of ones gives check result 1.

The server adds the positions of all failed parity checks:

`error_position = sum of failed parity positions`

This sum is the syndrome value and identifies the bit position to flip
for a single-bit error.

If every check passes, the syndrome is zero and the server reports no
error.

## 6. Code explanation

### Client: `hamming_client.c`

  ---------------------------------------------------------------------------
  Code / statement                        Explanation
  --------------------------------------- -----------------------------------
  `#define PORT 8080`                     Defines the TCP server port.

  `char data[100]`                        Stores the user-entered data bits.

  `char hamming[100]`                     Stores Hamming bits using positions
                                          beginning at index 1.

  `strlen(data)`                          Gets the number of data bits.

  `while ((1 << r) < (m + r + 1))`        Finds the required number of parity
                                          bits.

  `total = m + r`                         Calculates the final code length.

  Initialization loop                     Sets all Hamming positions to
                                          `'0'`.

  `(pos & (pos - 1)) != 0`                Identifies positions that are not
                                          powers of two, so they can hold
                                          data.

  `hamming[pos] = data[j]`                Places a data bit in a non-parity
                                          position.

  `parity_pos = 1 << p`                   Calculates parity positions 1, 2,
                                          4, 8, and so on.

  `if (pos & parity_pos)`                 Checks whether a position belongs
                                          to the current parity group.

  `count++`                               Counts covered data bits that are
                                          `1`.

  Even-parity assignment                  Sets the parity bit so the covered
                                          group has an even number of ones.

  Display loops                           Print positions and values from
                                          rightmost position to leftmost.

  `scanf("%d", &error_pos)`               Reads the optional error position.

  Bit-flipping `if/else`                  Changes the selected bit from 0 to
                                          1 or 1 to 0.

  `socket(...)`                           Creates the TCP client socket.

  `connect(...)`                          Connects to the server.

  `send(sock, &total, ...)`               Sends the number of code bits.

  `send(sock, hamming + 1, total, ...)`   Sends the code bytes, excluding the
                                          unused index 0.
  ---------------------------------------------------------------------------

### Server: `hamming_server.c`

  --------------------------------------------------------------------------
  Code / statement                       Explanation
  -------------------------------------- -----------------------------------
  `socket(...)`                          Creates the TCP listening socket.

  `bind(...)`                            Binds the socket to port `8080`.

  `listen(...)`                          Waits for a client connection.

  `accept(...)`                          Accepts the client.

  `recv(..., &total, ...)`               Receives the Hamming code length.

  `recv(..., hamming + 1, total, ...)`   Receives the code into positions
                                         starting at index 1.

  `hamming[total + 1] = '\0'`            Adds a string terminator after the
                                         received bits.

  Parity-count loop                      Calculates the number of parity
                                         positions needed.

  `parity_pos = 1 << p`                  Selects each parity position.

  `if (pos & parity_pos)`                Selects all bit positions covered
                                         by that parity check.

  `count++`                              Counts ones in the selected group,
                                         including the parity bit.

  `count % 2`                            Determines whether the even-parity
                                         check passes.

  `error_position += parity_pos`         Adds a failed parity position to
                                         the syndrome.

  `if (error_position == 0)`             Reports that no error was detected.

  Bit-flipping `if/else`                 Corrects the bit at the syndrome
                                         position.

  `close(...)`                           Closes the client and server
                                         sockets.
  --------------------------------------------------------------------------

## 7. Communication flow

1.  Start the server and wait for a connection.
2.  Start the client and enter the data bits.
3.  Client calculates parity bits and displays the Hamming code.
4.  Enter `0` for no error or a valid bit position to flip.
5.  Client connects and sends the code length followed by the code.
6.  Server receives and displays the code.
7.  Server recalculates all parity checks.
8.  Server calculates the syndrome.
9.  If the syndrome is non-zero, server flips the indicated bit and
    prints the corrected code.
10. Both programs close their sockets.

## 8. Example dry run

Take data bits:

`1011`

There are 4 data bits. Find `r`:

-   For `r = 2`: `2^2 = 4`, while `m + r + 1 = 7`; condition is not
    satisfied.
-   For `r = 3`: `2^3 = 8`, while `m + r + 1 = 8`; condition is
    satisfied.

Therefore:

-   Data bits `m = 4`
-   Parity bits `r = 3`
-   Total bits `= 7`
-   Parity positions are 1, 2, and 4.
-   Data positions are 3, 5, 6, and 7.

The source calculates the three parity bits and displays the generated
code. If you enter error position `5`, the client flips bit 5 before
sending. The server's failed parity checks combine to syndrome 5, so it
flips position 5 back.

The exact generated bit string is printed by the program and depends on
its right-to-left placement convention.

## 9. Expected output format (illustrative)

Client:

``` text
Enter data bits: 1011

----- HAMMING CODE GENERATION -----
Number of data bits   : 4
Number of parity bits : 3
P1 = <calculated bit>
P2 = <calculated bit>
P4 = <calculated bit>

Position: ...
Value:    ...

Hamming Code: <generated code>

Enter error position (0 for no error): 5

Bit at position 5 has been flipped.
Code sent to server: <code with bit 5 flipped>

Hamming code sent successfully.
```

Server:

``` text
Server waiting for connection...

----- HAMMING CODE RECEIVER -----
Received Hamming Code: <received code>
P1 check = ...
P2 check = ...
P4 check = ...

Error detected at position: 5
Corrected Hamming Code: <corrected code>
```

## 10. Compilation and execution

Compile:

``` bash
gcc hamming_server.c -o hamming_server
gcc hamming_client.c -o hamming_client
```

Use two terminals.

Terminal 1:

``` bash
./hamming_server
```

Terminal 2:

``` bash
./hamming_client
```

Start the server first.

## 11. Important implementation notes

-   The client reads data with `scanf("%s", data)` and does not limit
    the input length. Input longer than the buffer can overflow it.
-   The client does not validate that the entered data contains only `0`
    and `1`.
-   The server assumes the received `total` is valid and within the
    array capacity. It does not validate the length before receiving or
    indexing.
-   The `send()` and `recv()` calls are each used once for their fields.
    TCP may transfer fewer bytes than requested, so robust code should
    loop until all expected bytes are sent or received.
-   The server flips the bit at the calculated syndrome position. The
    method is intended for a single-bit error; a non-zero syndrome
    caused by multiple errors may not identify a correct bit.
-   The code uses native integer representation for `total`, so the
    client and server are expected to use compatible integer byte order
    and representation.

## 12. Important concepts to remember

-   Hamming code adds parity bits to data.
-   Parity positions are powers of two.
-   The source uses even parity.
-   The parity-bit count satisfies `2^r >= m + r + 1`.
-   Each parity bit checks positions selected by a bitwise mask.
-   The syndrome is the sum of failed parity positions.
-   A zero syndrome means no error was detected.
-   A non-zero syndrome identifies the single-bit position to correct
    under the single-bit-error assumption.

## 13. Memory trick

**Find parity count → Place parity slots → Fill data → Calculate even
parity → Send → Check parity → Find syndrome → Flip error bit.**
