# Selective Repeat (SR) Protocol -- TCP Client and Server

## 1. Aim

To demonstrate a Selective Repeat style reliability mechanism using TCP
sockets. The client sends packets in a window, tracks which packets have
been acknowledged, and retransmits only packets that remain
unacknowledged. The server records received packets, detects missing
sequence numbers, sends negative acknowledgements (NACKs) for missing
packets, and sends positive ACKs for received packets.

## 2. Files

-   `sr_client.c` -- accepts bit count, packet count, and simulated lost
    packet numbers; sends batches; processes ACK/NACK responses;
    retransmits unacknowledged packets.
-   `sr_server.c` -- accepts a client, records received packets, sends
    NACKs for missing expected packets when later packets arrive, and
    ACKs received packets.

Both use TCP port `8080`. The client connects to `127.0.0.1`; the server
binds to `INADDR_ANY`.

## 3. Important constants

The client and server define the same protocol values:

  Constant          Value Meaning
  --------------- ------- -----------------------------------
  `ACK`               `0` Positive acknowledgement
  `NACK`             `-1` Negative acknowledgement
  `END_BATCH`        `-2` Marks the end of one packet batch
  `MAX_PACKETS`     `100` Maximum supported packet count

The client accepts bit counts from 1 through 7 and calculates:

`window_size = 1 << (bits - 1)`

This is equivalent to:

`window_size = 2^(bits - 1)`

## 4. Algorithm

### Client algorithm

1.  Read the number of bits and validate that it is between 1 and 7.
2.  Calculate the window size as `2^(bits - 1)`.
3.  Read and validate the packet count (1 to 100).
4.  Read and validate the number of lost packets.
5.  Read each lost packet number, ensuring it is within range and not
    repeated.
6.  Create a TCP socket and connect to the server.
7.  Send the total packet count.
8.  Set `base = 1`.
9.  For each window:
    -   Calculate the window's end packet.
    -   Send every packet in the window except packet numbers marked as
        lost.
    -   Send `END_BATCH`.
    -   Receive ACK/NACK responses until the server sends `END_BATCH`.
    -   Mark positively acknowledged packets in `acked[]`.
    -   While any packet in the window is not acknowledged:
        -   Retransmit only unacknowledged packets.
        -   Send `END_BATCH`.
        -   Receive the next batch of responses.
    -   Move `base` to the packet after the completed window.
10. Display the transmission summary and close the socket.

### Server algorithm

1.  Create a TCP socket.
2.  Enable address reuse with `setsockopt()`.
3.  Bind to port `8080`, listen, and accept a client.
4.  Receive and validate the packet count.
5.  Initialize `expected = 1`.
6.  Until all packets have been received:
    -   Receive an integer message.
    -   If it is `END_BATCH`, send `END_BATCH` and continue.
    -   Validate that the message is a packet number in the valid range.
    -   Mark a new packet as received; identify duplicates.
    -   If a later packet arrives while `expected` is missing, send one
        NACK for `expected`.
    -   Send a positive ACK for the received packet.
    -   Advance `expected` across all consecutive packets already
        received.
7.  Display whether all packets arrived and close the sockets.

## 5. Logic explanation

### A. Window size

The client asks for the number of bits and calculates:

`window_size = 2^(bits - 1)`

For example, if `bits = 3`:

`window_size = 2^(3 - 1) = 4`

The client handles packets in groups of up to four.

### B. Lost packet simulation

The client asks the user to enter packet numbers that should be treated
as lost. It stores these in:

-   `lost[]` -- `1` means the packet is configured as lost in the
    initial transmission.
-   `acked[]` -- `1` means the client has received a positive ACK for
    that packet.

When the client first sends a window, it skips packet numbers marked in
`lost[]`. This simulates packet loss; the packet is not actually sent on
the socket during that initial batch.

### C. ACK and NACK

-   **ACK:** The server has received the packet identified by the
    accompanying sequence number.
-   **NACK:** The server is requesting the missing `expected` packet.

The server sends a NACK when it receives a packet with a sequence number
greater than `expected`, while the expected packet is not yet recorded
as received and a NACK has not already been sent for it.

The server then sends a positive ACK for the packet it did receive.

### D. Selective retransmission

After receiving the first response batch, the client checks each packet
in the current window. If `acked[i]` is zero, that packet is pending.
The client retransmits only those pending packets, rather than
retransmitting every packet in the window.

This repeats until every packet in the window has been acknowledged.
Then the client advances to the next window.

### E. Why `END_BATCH` is used

TCP is a byte stream. The program uses `END_BATCH` as an
application-level marker to tell the other side that the current group
of packet messages or responses is complete.

The client sends this marker after each initial batch and retransmission
batch. The server replies with the marker when it receives it. This lets
the client know when to stop reading responses for that batch.

### F. Why `send_int()` and `recv_int()` are used

These helper functions transfer exactly one integer's worth of bytes:

-   `send_int()` keeps calling `send()` until all bytes of the integer
    have been sent.
-   `recv_int()` keeps calling `recv()` until all bytes of the integer
    have been received.
-   They return `-1` if the connection fails or a send/receive operation
    returns zero or a negative value.

This is more reliable for fixed-size integer messages than assuming one
`send()` or `recv()` always transfers the complete integer.

## 6. Code explanation

### Client: `sr_client.c`

  -----------------------------------------------------------------------
  Code / statement                    Explanation
  ----------------------------------- -----------------------------------
  `#define PORT 8080`                 TCP port used by the server.

  `#define MAX_PACKETS 100`           Maximum packet count.

  `#define ACK 0`, `NACK -1`,         Defines response and batch marker
  `END_BATCH -2`                      values.

  `send_int()`                        Sends all bytes of one integer,
                                      handling partial sends.

  `recv_int()`                        Receives all bytes of one integer,
                                      handling partial receives.

  `int lost[...] = {0}`               Initializes the simulated-loss
                                      array to zero.

  `int acked[...] = {0}`              Initializes all ACK states to not
                                      acknowledged.

  `scanf()` for `bits`                Reads the number of bits and
                                      validates its range.

  `1 << (bits - 1)`                   Calculates the window size.

  `scanf()` for `packets`             Reads and validates the total
                                      packet count.

  `scanf()` for `lost_count`          Reads how many packet numbers will
                                      be simulated as lost.

  `lost[x] = 1`                       Marks packet `x` as lost in the
                                      initial batch.

  `socket(...)`                       Creates the TCP client socket.

  `connect(...)`                      Connects to the server.

  `send_int(sock, packets)`           Sends the total packet count.

  `int base = 1`                      Sets the first packet of the
                                      current window.

  `end = base + window_size - 1`      Calculates the last packet in the
                                      current window.

  `if (end > packets)`                Prevents the last window from
                                      extending beyond the total packet
                                      count.

  `if (lost[i])`                      Skips packets marked as lost during
                                      initial transmission.

  `send_int(sock, i)`                 Sends a packet number.

  `send_int(sock, END_BATCH)`         Marks the end of the current send
                                      batch.

  `recv_int(sock, &status)`           Receives an ACK, NACK, or batch
                                      marker.

  `status == END_BATCH`               Ends the current response-reading
                                      loop.

  `recv_int(sock, &seq)`              Receives the packet number
                                      associated with ACK/NACK.

  `acked[seq] = 1`                    Records a positive ACK.

  `pending`                           Counts packets in the current
                                      window that are not yet
                                      acknowledged.

  `if (!acked[i])`                    Selects a packet that still needs
                                      acknowledgement.

  `retransmissions++`                 Increments the retransmission
                                      counter.

  `base = end + 1`                    Moves to the next window after this
                                      one is complete.

  Summary `printf()` calls            Display bits, window size, packets,
                                      and retransmissions.
  -----------------------------------------------------------------------

### Server: `sr_server.c`

  --------------------------------------------------------------------------------------
  Code / statement                                   Explanation
  -------------------------------------------------- -----------------------------------
  `send_int()` and `recv_int()`                      Transfer complete integer messages.

  `received[...] = {0}`                              Tracks which packet numbers have
                                                     arrived.

  `nack_sent[...] = {0}`                             Prevents repeated NACKs for the
                                                     same missing expected packet until
                                                     it is received.

  `expected = 1`                                     The first packet number the server
                                                     expects in order.

  `socket(...)`                                      Creates the TCP server socket.

  `setsockopt(... SO_REUSEADDR ...)`                 Allows the address/port to be
                                                     reused more readily after a
                                                     previous run.

  `bind(...)`                                        Binds the socket to port `8080`.

  `listen(...)`                                      Starts listening for a client.

  `accept(...)`                                      Accepts the client connection.

  `recv_int(..., &packets)`                          Receives and validates the total
                                                     packet count.

  `while (expected <= packets)`                      Processes messages until all packet
                                                     numbers have been received.

  `recv_int(..., &msg)`                              Receives a packet number or batch
                                                     marker.

  `if (msg == END_BATCH)`                            Ends the current batch and sends
                                                     the marker back.

  `if (msg < 1 || msg > packets)`                    Rejects packet numbers outside the
                                                     valid range.

  `received[seq] = 1`                                Records a newly received packet.

  `if (seq > expected && !received[expected] ...)`   Detects that an earlier expected
                                                     packet is missing when a later
                                                     packet arrives.

  `send_int(client_fd, NACK)`                        Sends the negative acknowledgement
                                                     status.

  `send_int(client_fd, expected)`                    Identifies which packet is missing.

  `send_int(client_fd, ACK)`                         Sends a positive acknowledgement
                                                     status.

  `send_int(client_fd, seq)`                         Identifies the packet that was
                                                     positively acknowledged.

  `while (received[expected]) expected++`            Advances the next expected in-order
                                                     packet across consecutive packets
                                                     already received.

  `close(...)`                                       Closes the connected and listening
                                                     sockets.
  --------------------------------------------------------------------------------------

## 7. Communication flow

1.  Start the server. It creates the socket, binds, listens, and waits.
2.  Start the client and enter bit count, total packets, and simulated
    lost packet numbers.
3.  The client connects and sends the total packet count.
4.  The client sends the packets in the first window, skipping
    configured losses.
5.  The client sends `END_BATCH`.
6.  The server receives each packet:
    -   It stores newly received packet numbers.
    -   If a later packet arrives while an earlier expected packet is
        missing, it sends NACK plus the missing number.
    -   It sends ACK plus the received packet number.
7.  The server sends `END_BATCH` after the client's batch marker.
8.  The client records ACKs and retransmits only unacknowledged packets.
9.  The process repeats until all packets in the current window are
    acknowledged.
10. The client advances to the next window.
11. After all packets are acknowledged, the client prints its summary
    and both sides close.

## 8. Example dry run

Assume:

-   Number of bits = `3`
-   Total packets = `5`
-   Number of lost packets = `1`
-   Lost packet number = `2`

Window size:

`2^(3 - 1) = 4`

### First window: packets 1 to 4

Initial client actions:

-   Packet 1 is sent.
-   Packet 2 is skipped because it is marked lost.
-   Packet 3 is sent.
-   Packet 4 is sent.
-   Client sends `END_BATCH`.

Server-side behavior, in order:

-   Receives packet 1 and sends ACK 1.
-   Receives packet 3 while packet 2 is still missing; sends NACK 2,
    then ACK 3.
-   Receives packet 4 and sends ACK 4.
-   Receives `END_BATCH` and returns `END_BATCH`.

Client-side result:

-   ACKed: 1, 3, 4.
-   Not ACKed: 2.
-   Retransmits packet 2 only.

The server receives packet 2, marks it received, and sends ACK 2. The
client can now complete the first window.

### Second window: packet 5

-   Client sends packet 5 and `END_BATCH`.
-   Server receives packet 5 and sends ACK 5, then returns the batch
    marker.
-   Client marks packet 5 acknowledged and finishes.

The client reports one retransmission for this example.

## 9. Expected output (illustrative)

Client input:

``` text
Enter number of bits: 3
Enter number of packets: 5
Enter number of lost packets: 1
Enter lost packet numbers (1-based):
2
```

Representative client messages:

``` text
Window size = 4
Connected to server.

Window: 1 to 4
Packet 1 sent.
Packet 2 is LOST.
Packet 3 sent.
Packet 4 sent.
ACK received for packet 1
-ve ACK received for packet 2
ACK received for packet 3
ACK received for packet 4

Retransmission round
Retransmitting packet 2
ACK received for packet 2

Window 1 to 4 completed.
```

The next window processes packet 5. The final summary for this scenario
includes:

``` text
All packets acknowledged.

TRANSMISSION SUMMARY
Number of bits       : 3
Window size          : 4
Total packets        : 5
Total retransmissions: 1
```

The server's exact print order follows the packet messages it receives.
Since TCP is used, both terminals may display their output at different
moments.

## 10. Compilation and execution

Compile:

``` bash
gcc sr_server.c -o sr_server
gcc sr_client.c -o sr_client
```

Open two terminals.

Terminal 1:

``` bash
./sr_server
```

Terminal 2:

``` bash
./sr_client
```

Start the server before the client.

## 11. Important concepts to remember

-   Selective Repeat retransmits only packets that have not been
    acknowledged.
-   The sender keeps an ACK status for each packet.
-   The receiver can accept and remember packets that arrive after a
    missing packet.
-   `expected` tracks the first packet not yet received in the
    consecutive in-order sequence.
-   ACK and NACK are represented by integer status values.
-   The sequence number follows the status value in each response.
-   `END_BATCH` is an application-level marker used to delimit a group
    of messages over TCP.
-   The configured lost packets are skipped by the client during initial
    sending; this is a controlled simulation of loss.
-   The code's window calculation is based on `2^(bits - 1)`.

## 12. Memory trick

**Choose bits → Calculate window → Mark losses → Send window → Read
ACK/NACK → Retransmit only pending packets → Next window.**

Remember: **Selective Repeat = selectively repeat only what is not
ACKed.**
