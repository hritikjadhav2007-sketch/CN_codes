# Sliding Window Protocol -- TCP Client and Server

## 1. Aim

To calculate and display sliding-window transmission parameters using
propagation time and transmission time, and transfer those calculated
values from a TCP client to a server.

## 2. Files

-   `sliding_client.c` -- reads timing inputs, calculates window-related
    values, simulates packet/ACK timing, and sends the calculated values
    to the server.
-   `sliding_server.c` -- accepts a TCP connection, receives the
    calculated values, and displays them.

Both programs use TCP port `8080`. The client connects to `127.0.0.1`;
the server binds to `INADDR_ANY`.

## 3. Algorithm

### Client algorithm (as intended by the source)

1.  Create a TCP socket and connect to the server.
2.  Read propagation time `tp` and transmission time `tt`.
3.  Check that `tt` is greater than zero.
4.  Calculate `a = tp / tt`.
5.  Calculate `max_packets = 1 + 2a`.
6.  Calculate `n = floor(log2(max_packets))`.
7.  Calculate `power = 2^n` using a bit shift.
8.  Calculate the window size using the smaller of `max_packets` and
    `power`, rounded down.
9.  Calculate total packets by rounding `max_packets` down.
10. Simulate packet send times and ACK times using arrays.
11. Send the calculated values to the server in a fixed sequence.
12. Print the calculated parameters and end time.
13. Close the socket.

### Server algorithm

1.  Create a TCP socket.
2.  Set the server address to IPv4, port `8080`, and `INADDR_ANY`.
3.  Bind and listen.
4.  Accept a client connection.
5.  Receive each value in the same order in which the client sends it.
6.  Display the received timing and window parameters.
7.  Close both sockets.

## 4. Logic explanation

### Parameter calculations

The client uses these formulas:

-   `a = tp / tt`
-   `max_packets = 1 + 2 × a`
-   `n = floor(log2(max_packets))`
-   `power = 2^n`
-   `window_size = floor(min(max_packets, power))`
-   `total_packets = floor(max_packets)`

Here `tp` is propagation time and `tt` is transmission time. The code
uses `floor()` and `log2()` from `<math.h>`.

### Simulated packet and ACK timing

The client initializes:

-   `base = 1` -- oldest packet being considered.
-   `next_packet = 1` -- next packet number to send.
-   `sender_free = 1.0` -- simulated time at which the sender can next
    send.
-   `ack_delay = 2 × tp` -- simulated ACK delay.

It sends packets while `next_packet` is less than `base + window_size`.
Each packet's send time is stored in `send_time[]`; its expected ACK
time is stored in `ack_time[]` as `sender_free + ack_delay`. Then
`sender_free` advances by `tt`.

After sending the current window, the code checks whether the ACK time
for `base` is later than `sender_free`. If so, it moves `sender_free` to
that ACK time. It prints the ACK for `base` and increments `base`. The
final end time is taken from `ack_time[total_packets]`.

**Source-specific observation:** This is a simplified timing simulation.
It does not send individual packet numbers to the server. The client
sends the calculated summary values after the local simulation, and the
server prints them.

## 5. Code explanation

### Client: `sliding_client.c`

  ---------------------------------------------------------------------------------------
  Code / statement                                    Explanation
  --------------------------------------------------- -----------------------------------
  `#include <stdio.h>`                                Input and output functions.

  `#include <stdlib.h>`                               General utilities and `exit()`.

  `#include <unistd.h>`                               Socket closing through `close()`.

  `#include <arpa/inet.h>`                            IPv4 socket address functions.

  `#include <math.h>`                                 `floor()`, `log2()`, and `fmin()`.

  `#define PORT 8080`                                 Server port.

  `#define max_pkt 10000`                             Maximum array capacity used for
                                                      timing arrays.

  `socket(AF_INET, SOCK_STREAM, 0)`                   Creates a TCP socket.

  `connect(...)`                                      Connects to the local server.

  `scanf("%f", &tp)`                                  Reads propagation time.

  `scanf("%f", &tt)`                                  Reads transmission time.

  `if (tt <= 0)`                                      Rejects a non-positive transmission
                                                      time.

  `a = tp / tt`                                       Calculates the ratio of propagation
                                                      to transmission time.

  `1 + 2 * a`                                         Calculates the source's
                                                      maximum-packet expression.

  `floor(log2(max_packets))`                          Finds the integer bit count used by
                                                      the program.

  `1 << n`                                            Calculates `2^n` using a left bit
                                                      shift.

  `fmin(max_packets, power)`                          Selects the smaller value for the
                                                      window calculation.

  `float send_time[max_pkt]`                          Stores simulated send times.

  `float ack_time[max_pkt]`                           Stores simulated ACK times.

  `while (base <= total_packets)`                     Continues until all packet
                                                      positions are processed.

  `next_packet < base + window_size`                  Sends up to the current window
                                                      boundary.

  `send_time[next_packet] = sender_free`              Records the simulated send time.

  `ack_time[next_packet] = sender_free + ack_delay`   Records the expected ACK time.

  `sender_free += tt`                                 Advances sender availability by one
                                                      transmission time.

  `if (ack_time[base] > sender_free)`                 Waits in the simulation if the
                                                      oldest packet's ACK is later.

  `base++`                                            Advances the oldest packet
                                                      position.

  `end_time = ack_time[total_packets]`                Stores the final packet's ACK time.

  `send(sock, ...)`                                   Sends each calculated value to the
                                                      server.

  `close(sock)`                                       Closes the client socket.
  ---------------------------------------------------------------------------------------

### Server: `sliding_server.c`

  ------------------------------------------------------------------------
  Code / statement                     Explanation
  ------------------------------------ -----------------------------------
  `socket(AF_INET, SOCK_STREAM, 0)`    Creates the TCP listening socket.

  `server_addr.sin_family = AF_INET`   Selects IPv4.

  `htons(PORT)`                        Sets port `8080`.

  `INADDR_ANY`                         Binds to all local interfaces.

  `bind(...)`                          Assigns the address and port.

  `listen(server_fd, 5)`               Starts listening for client
                                       connections.

  `accept(...)`                        Accepts one client.

  `recv(client_fd, &tp, ...)`          Receives propagation time.

  Subsequent `recv()` calls            Receive the remaining values in the
                                       order sent by the client.

  `printf(...)`                        Displays the received parameters.

  `close(client_fd)`                   Closes the connected socket.

  `close(server_fd)`                   Closes the listening socket.
  ------------------------------------------------------------------------

## 6. Client-server communication flow

1.  Run the server; it binds to port `8080` and waits.
2.  Run the client; it connects to `127.0.0.1:8080`.
3.  The client reads `tp` and `tt`.
4.  The client calculates the ratio, maximum-packet expression, bit
    count, power, window size, packet count, transmission count, ACK
    count, and end time.
5.  The client sends these values one after another over TCP.
6.  The server receives them in the same order and prints them.
7.  Both sides close their sockets.

The client does not wait for a response containing packet ACKs from the
server. The ACK count in this program is a calculated summary value.

## 7. Example calculation

Assume:

-   `tp = 2`
-   `tt = 1`

Then:

-   `a = 2 / 1 = 2`
-   `max_packets = 1 + 2(2) = 5`
-   `n = floor(log2(5)) = 2`
-   `power = 2^2 = 4`
-   `window_size = floor(min(5, 4)) = 4`
-   `total_packets = floor(5) = 5`

The source then simulates packet send and ACK times using `tt = 1` and
`ack_delay = 2 × tp = 4`.

This example illustrates the formula calculations. The exact printed
timing sequence depends on the source's loop and its variable values.

## 8. Important source-code issue: client variable names

The uploaded `sliding_client.c` has inconsistent variable declarations
and uses. As uploaded, it is expected to fail compilation.

Examples:

-   It declares `int win_size;` but later uses `window_size`.
-   It declares `int total;` but later uses `total_packets`.
-   It declares `int acks;` but later sends and prints `total_acks`.
-   `total_packets` and `total_acks` are used without matching
    declarations in the shown source.
-   `total_transmissions` is declared and assigned, but its surrounding
    calculations depend on the unresolved `total_packets` name.

These names need to be made consistent before the program can compile.
The README preserves the uploaded source's apparent intent and does not
silently edit the C file.

There are also practical limits to consider: the arrays have a fixed
size of `max_pkt` entries, but the source does not validate that the
calculated packet count fits within that capacity. The socket `send()`
and `recv()` calls also do not check for partial transfers.

## 9. Compilation and execution

Compile the server:

``` bash
gcc sliding_server.c -o sliding_server
```

Compile the client after correcting the inconsistent variable names:

``` bash
gcc sliding_client.c -o sliding_client -lm
```

`-lm` links the math library used by `floor()`, `log2()`, and `fmin()`.

Run in two terminals:

Terminal 1:

``` bash
./sliding_server
```

Terminal 2:

``` bash
./sliding_client
```

Start the server first. The client source must be corrected before this
run sequence can work.

## 10. Important concepts to remember

-   A sliding window allows multiple packets to be outstanding before
    acknowledgements arrive.
-   `tp` means propagation time.
-   `tt` means transmission time.
-   `floor()` rounds a floating-point value down to an integer-valued
    result.
-   `log2(x)` calculates the base-2 logarithm.
-   `1 << n` is a bitwise way to calculate `2^n` for suitable
    non-negative `n`.
-   TCP is a byte stream; separate `send()` calls are not guaranteed to
    correspond to separate `recv()` calls in general. Robust programs
    frame messages and loop until the required bytes are transferred.
-   In this particular program, packet timing is simulated in the
    client; the server receives summary values rather than individual
    packet traffic.

## 11. Memory trick

**Read times → Calculate ratio → Calculate window → Simulate sends/ACKs
→ Send summary → Server displays.**

Remember the formulas in order: **a → max packets → n → 2ⁿ → window
size.**
