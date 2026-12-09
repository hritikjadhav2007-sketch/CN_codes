# Go-Back-N (GBN) ARQ -- TCP Client and Server

## 1. Aim

To demonstrate the Go-Back-N Automatic Repeat reQuest (ARQ) protocol
using TCP sockets. The client sends packets in windows, receives
cumulative acknowledgements, and moves its sending base according to the
highest ACK. The server simulates packet loss at a configured interval
and sends cumulative ACKs.

## 2. Files

-   `gbn_client.c` -- reads the window size, total packet count, and
    loss interval; sends packet numbers and transmission types; receives
    ACKs; and retransmits windows when acknowledgements do not advance.
-   `gbn_server.c` -- receives configuration and packets, simulates
    designated packet losses, accepts only the next expected packet, and
    sends cumulative ACK values.

Both programs use TCP port `8080`. The client connects to `127.0.0.1`;
the server binds to `INADDR_ANY`.

## 3. Go-Back-N concept

Go-Back-N is a sliding-window ARQ protocol. The sender can transmit
multiple packets before receiving acknowledgements. The receiver accepts
packets in order and uses cumulative acknowledgements.

If a packet is lost, later packets that arrive out of order are
discarded by the receiver. The sender must go back to the first
unacknowledged packet and retransmit from there.

In this uploaded implementation, the server simulates selected losses
and sends duplicate cumulative ACKs. The client sends a complete window
again when the returned ACKs do not move its base past the current
window.

## 4. Important values and message format

The client defines:

-   `PORT = 8080`
-   `SERVER_IP = "127.0.0.1"`
-   `TIMEOUT_SEC = 3`

The server receives three configuration integers:

1.  `window_size`
2.  `total_packets`
3.  `loss_interval`

For each packet, the client sends two integers:

1.  Packet number
2.  Transmission type (`1` for initial transmission, `2` for
    retransmission)

The client sends integer `-1` at the end to signal completion.

## 5. Algorithm

### Client algorithm

1.  Read window size, total packet count, and loss interval.
2.  Reject values that are not positive.
3.  Create a TCP socket and connect to the server.
4.  Send the three configuration values.
5.  Set the receive timeout to 3 seconds.
6.  Initialize `base = 1` and transmission counters to zero.
7.  While `base` is not greater than the total packet count:
    -   Calculate `end = base + window_size - 1`, limited to the final
        packet.
    -   Decide whether this batch is marked as a retransmission.
    -   Send every packet number from `base` through `end`, together
        with its type.
    -   Count transmissions and retransmissions.
    -   Set `highest_ack = base - 1`.
    -   Receive one ACK for each packet in the batch.
    -   Keep the largest ACK value received.
    -   If receiving fails or times out, stop the loop.
    -   Set `base = highest_ack + 1`.
8.  Send `-1` to signal completion.
9.  Print packet and transmission totals.
10. Close the socket.

### Server algorithm

1.  Create a TCP socket and enable address reuse.
2.  Bind to port `8080`, listen, and accept a client.
3.  Receive the window size, total packet count, and loss interval.
4.  Allocate a `dropped[]` array to remember which designated packets
    have already been dropped.
5.  Initialize `expected = 1`.
6.  Repeatedly receive a packet number.
7.  If the packet number is `-1`, finish the transmission.
8.  Receive the packet's transmission type and display it.
9.  Determine whether the packet is a designated loss:
    -   Packet number must be at least `loss_interval`.
    -   `(packet - loss_interval) % 2` must equal zero.
10. If it is designated and has not been dropped before:
    -   Mark it as dropped.
    -   Send cumulative ACK `expected - 1`.
11. Otherwise:
    -   If packet equals `expected`, accept it, increment `expected`,
        and ACK that packet.
    -   If packet is greater than `expected`, discard it and send ACK
        `expected - 1`.
    -   If packet is less than `expected`, treat it as a duplicate and
        send ACK `expected - 1`.
12. Free allocated memory and close sockets.

## 6. Logic explanation

### A. Window calculation

The client calculates:

`end = base + window_size - 1`

If this exceeds `total_packets`, it reduces `end` to `total_packets`.

For example, if `base = 1` and `window_size = 4`, the first window
contains packets 1 through 4.

### B. Cumulative ACK

The server maintains:

`expected = 1`

This represents the next packet number it needs in order.

When the server receives exactly the expected packet:

1.  It accepts the packet.
2.  It increments `expected`.
3.  It sends an ACK equal to the accepted packet number.

When it receives a packet greater than `expected`, the expected packet
is missing. The server discards the later packet and sends:

`expected - 1`

This is a cumulative ACK for the last consecutive packet received
correctly.

### C. Simulated packet loss

The server uses this condition:

`packet >= loss_interval && (packet - loss_interval) % 2 == 0`

For a loss interval of 3, designated packet numbers are:

`3, 5, 7, 9, 11, ...`

Each designated packet is dropped only on its first arrival. The
`dropped[]` array remembers this.

When a packet is dropped, the server sends the current cumulative ACK
(`expected - 1`) instead of remaining silent. This allows the client to
receive a response for that packet position.

### D. Sender's highest ACK

For each window, the client initializes:

`highest_ack = base - 1`

It receives one ACK integer for every packet sent in that window. It
retains the largest ACK value.

After the batch:

`base = highest_ack + 1`

If the ACKs cover the whole window, the base advances beyond the window.
If a packet was lost and the receiver could not advance beyond it, the
base remains at that first unacknowledged position. The next loop sends
the range again.

### E. Timeout

The client sets `SO_RCVTIMEO` to 3 seconds. If `recv_int()` cannot
receive the next complete ACK, the client prints a timeout or
connection-failure message and stops the sending loop to avoid
continuing forever.

**Source-specific behavior:** The code does not implement a separate
timer for each packet. It uses a socket receive timeout while waiting
for the batch's ACK values.

## 7. Code explanation

### Client: `gbn_client.c`

  -----------------------------------------------------------------------
  Code / statement                    Explanation
  ----------------------------------- -----------------------------------
  `PORT 8080`                         Server TCP port.

  `SERVER_IP "127.0.0.1"`             Server address is the local
                                      machine.

  `TIMEOUT_SEC 3`                     Receive timeout in seconds.

  `send_int()`                        Loops until all bytes of one
                                      integer are sent.

  `recv_int()`                        Loops until all bytes of one
                                      integer are received.

  `send_packet()`                     Sends a packet number followed by
                                      its transmission type.

  `scanf()` for `window_size`         Reads the number of packets per
                                      window.

  `scanf()` for `total_packets`       Reads the total number of packets.

  `scanf()` for `loss_interval`       Reads the loss pattern's starting
                                      interval.

  Input validation                    Rejects zero or negative
                                      configuration values.

  `socket(...)`                       Creates the TCP client socket.

  `memset(&server_addr, 0, ...)`      Clears the server address
                                      structure.

  `inet_pton(...)`                    Converts the IPv4 text address into
                                      binary form.

  `connect(...)`                      Connects to the server.

  Initial `send_int()` calls          Send window size, packet count, and
                                      loss interval.

  `setsockopt(... SO_RCVTIMEO ...)`   Sets a 3-second receive timeout.

  `while (base <= total_packets)`     Continues while packets remain.

  `end = base + window_size - 1`      Calculates the end of the current
                                      window.

  `if (base != 1)`                    In this source, marks later batches
                                      as retransmissions.

  `send_packet(...)`                  Sends packet number and type.

  `total_transmissions++`             Counts every packet transmission.

  `total_retransmissions++`           Counts sends classified as
                                      retransmissions.

  `highest_ack = base - 1`            Starts with no new cumulative
                                      progress in this batch.

  `recv_int(sock, &ack)`              Receives one ACK value.

  `if (ack > highest_ack)`            Tracks the largest cumulative ACK.

  `base = highest_ack + 1`            Advances the sender to the first
                                      packet not cumulatively
                                      acknowledged.

  `send_int(sock, -1)`                Signals the server that
                                      transmission is finished.
  -----------------------------------------------------------------------

### Server: `gbn_server.c`

  ------------------------------------------------------------------------------
  Code / statement                           Explanation
  ------------------------------------------ -----------------------------------
  `send_int()`                               Sends a complete integer.

  `recv_int()`                               Receives a complete integer.

  `socket(...)`                              Creates the server socket.

  `setsockopt(... SO_REUSEADDR ...)`         Allows local address reuse.

  `INADDR_ANY`                               Listens on all local network
                                             interfaces.

  `bind(...)`                                Binds to port `8080`.

  `listen(...)`                              Waits for client connections.

  `accept(...)`                              Accepts one client.

  Initial `recv_int()` calls                 Receive window size, total packets,
                                             and loss interval.

  `calloc(total_packets + 1, sizeof(int))`   Allocates and zero-initializes the
                                             dropped-packet tracking array.

  `expected = 1`                             Tracks the next in-order packet
                                             required.

  `recv_int(..., &packet)`                   Receives a packet number or the
                                             `-1` completion marker.

  `recv_int(..., &type)`                     Receives the packet transmission
                                             type.

  `designated_loss`                          Checks whether the packet belongs
                                             to the configured loss pattern.

  `dropped[packet] = 1`                      Remembers that this packet's one
                                             simulated drop has occurred.

  `send_int(..., expected - 1)`              Sends the current cumulative ACK
                                             when a packet is dropped or out of
                                             order.

  `if (packet == expected)`                  Checks whether the packet is the
                                             next one needed.

  `expected++`                               Advances the receiver's next
                                             expected packet.

  `if (packet > expected)`                   Identifies an out-of-order packet
                                             and discards it.

  `else` branch                              Handles a duplicate packet that was
                                             already behind the expected
                                             position.

  `free(dropped)`                            Releases the allocated tracking
                                             array.

  `close(...)`                               Closes the connected and listening
                                             sockets.
  ------------------------------------------------------------------------------

## 8. Communication flow

1.  Start the server; it waits on port `8080`.
2.  Start the client and enter window size, total packets, and loss
    interval.
3.  Client connects and sends the configuration.
4.  Client sends a window of packet-number/type pairs.
5.  Server receives each packet:
    -   It may simulate a first-arrival loss for a designated packet.
    -   It accepts only the next expected packet.
    -   It discards later out-of-order packets.
    -   It sends a cumulative ACK value.
6.  Client receives the ACK values for the batch and identifies the
    highest ACK.
7.  Client advances `base` to one greater than the highest ACK.
8.  If the window was not fully acknowledged, the client sends from the
    first unacknowledged packet again.
9.  When all packets are acknowledged, the client sends `-1`.
10. Server detects the completion marker and exits its receive loop.

## 9. Example dry run

Assume:

-   Window size = `3`
-   Total packets = `6`
-   Loss interval = `3`

The server's designated first-arrival loss sequence begins with:

`3, 5, 7, ...`

Only packet numbers within the configured total are relevant, so packets
3 and 5 are designated for loss.

### First window: packets 1 to 3

-   Client sends packets 1, 2, and 3.
-   Server accepts packet 1 and sends ACK 1.
-   Server accepts packet 2 and sends ACK 2.
-   Server drops packet 3 on its first arrival and sends duplicate ACK
    2.
-   Client receives ACK values 1, 2, and 2.
-   Highest ACK is 2, so new base becomes 3.

### Next window: packets 3 to 5

-   Client sends packets 3, 4, and 5, marked as retransmissions by this
    source.
-   Packet 3 is no longer dropped because its first designated drop has
    already happened; the server accepts it and advances `expected`.
-   Packet 4 is accepted.
-   Packet 5 is dropped on its first arrival, and the server sends the
    last cumulative ACK.
-   The client keeps the base at the first packet not cumulatively
    acknowledged.

### Final progress

The client repeats from the unacknowledged base. Once packet 5 is
accepted on a later arrival, packet 6 can be accepted and acknowledged.
The sender then advances beyond the final packet and sends the `-1`
completion marker.

The exact printed sequence depends on the batch boundaries and ACKs
returned by the server.

## 10. Expected output format (illustrative)

Client:

``` text
Enter window size: 3
Enter total packets: 6
Enter loss interval: 3

--- GO-BACK-N ARQ ---

Sending window: 1 to 3
Sending packet 1
Sending packet 2
Sending packet 3
ACK received: 1
ACK received: 2
ACK received: 2

Sending window: 3 to 5
Retransmitting packet 3
Retransmitting packet 4
Retransmitting packet 5
...
--- SUMMARY ---
Total packets: 6
Total transmissions: <count>
Total retransmissions: <count>
```

Server:

``` text
Server waiting for client...

Window size: 3
Total packets: 6
Loss interval: 3

--- RECEIVER ---

Received packet 1 (initial)
Packet 1 accepted.
ACK 1 sent.
...
SIMULATED LOSS: Packet 3 dropped.
Duplicate ACK 2 sent.
```

Ellipses and placeholders indicate messages or totals that depend on the
complete run.

## 11. Compilation and execution

Compile:

``` bash
gcc gbn_server.c -o gbn_server
gcc gbn_client.c -o gbn_client
```

Use two terminals.

Terminal 1:

``` bash
./gbn_server
```

Terminal 2:

``` bash
./gbn_client
```

Start the server before the client.

## 12. Important implementation notes

-   The client labels every batch after the first as a retransmission
    using `base != 1`. This is a simplified classification. A later
    batch can contain new packets as well as packets being resent, so
    the printed retransmission count may classify all packets in such a
    batch as retransmissions.
-   The client sends a complete current window and expects one ACK
    integer per packet sent. The server sends one ACK value for each
    packet it processes, including duplicate cumulative ACK values for
    dropped or out-of-order packets.
-   The server accepts only the packet equal to `expected`; later
    packets are discarded, which reflects the receiver behavior used in
    Go-Back-N.
-   The client sets a 3-second socket receive timeout. If an ACK cannot
    be read, the client breaks out of its main loop and then sends the
    completion marker. Thus a timeout can stop the transfer before all
    packets have been acknowledged.
-   The source sends native integer bytes directly. For portability
    across machines with different byte order or integer representation,
    encode integers in a defined network format.
-   The client does not validate that `window_size` is reasonably
    bounded relative to available resources; it only checks that it is
    positive.
-   The server allocates `dropped` based on the received packet count.
    It relies on the client configuration and does not independently
    validate that `total_packets` is positive and within a safe upper
    limit before allocation.

## 13. Important concepts to remember

-   ARQ means Automatic Repeat reQuest.
-   Go-Back-N uses a sending window.
-   The receiver accepts packets in order.
-   Out-of-order packets are discarded.
-   ACKs are cumulative.
-   A duplicate ACK indicates that the receiver has not advanced beyond
    an earlier packet.
-   The sender resumes from `highest_ack + 1`.
-   A timeout indicates that the sender did not receive the expected
    response in time.

## 14. Memory trick

**Send window → Receive cumulative ACKs → Find highest ACK → Move base →
Go back and resend if needed.**

Remember: **Go-Back-N goes back to the first unacknowledged packet and
sends from there again.**
