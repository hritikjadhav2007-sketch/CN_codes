# Stop-and-Wait ARQ with Timeout -- TCP Client and Server

## 1. Aim

To demonstrate a Stop-and-Wait ARQ-style retransmission process. The
client sends packets one at a time, waits for an ACK for normal packets,
and simulates a timeout followed by retransmission for packet numbers
entered as lost. The server drops the first arrival of each configured
lost packet and accepts its retransmission.

## 2. Files

-   `arq_client.c` -- reads propagation time, transmission time, packet
    count, and lost packet numbers; calculates RTT and simulates
    timeout/retransmission timing.
-   `arq_server.c` -- receives the configuration, simulates
    first-attempt packet loss, sends ACKs for packets it accepts, and
    prints a receiver-side timeline.

Both programs use TCP port `8080`. The client connects to `127.0.0.1`;
the server listens on all local interfaces.

## 3. Stop-and-Wait ARQ concept

Stop-and-Wait allows only one packet to be outstanding at a time.

1.  Sender transmits a packet.
2.  If the packet is received, the receiver sends an ACK.
3.  Sender receives the ACK and moves to the next packet.
4.  If the packet is lost, the sender waits for a timeout and
    retransmits it.

This source uses a simplified timeout duration of three round-trip
times.

## 4. Important formulas and values

The client calculates:

`RTT = 2 × (tp + tt)`

where:

-   `tp` = propagation time.
-   `tt` = transmission time.
-   `RTT` = round-trip time used by the simulation.

Timeout:

`Timeout = 3 × RTT`

The simulated clock starts at:

`current_time = 1 ms`

For a packet that is not configured as lost, the client advances by one
RTT after receiving its ACK. For a configured lost packet, it advances
by three RTTs before retransmitting, then advances by one RTT after the
ACK.

## 5. Algorithm

### Client algorithm

1.  Create a TCP socket and connect to the server.
2.  Read propagation time `tp`.
3.  Read transmission time `tt`.
4.  Read the total number of packets.
5.  Read the number of lost packets and their packet numbers.
6.  Send packet count, lost count, lost packet list, `tp`, and `tt` to
    the server.
7.  Calculate `RTT = 2 × (tp + tt)`.
8.  Set simulated current time to `1 ms`.
9.  For each packet from 1 through the packet count:
    -   Check whether its number is in the lost list.
    -   Record its send time.
    -   Send the packet number.
    -   If it is not lost, receive its ACK and add one RTT.
    -   If it is lost, wait three RTTs in the simulation, record
        timeout/retry time, resend the packet, receive its ACK, and add
        one RTT.
10. Print the sender timeline, timer counts, and total time.
11. Close the socket.

### Server algorithm

1.  Create a TCP socket.
2.  Bind to port `8080`, listen, and accept the client.
3.  Receive packet count, lost count, and lost packet list.
4.  Receive propagation and transmission times.
5.  Calculate RTT and initialize its simulated clock.
6.  Mark the configured packet numbers in `first_attempt[]`.
7.  Repeatedly receive packet numbers:
    -   Record the event.
    -   If this is the first arrival of a configured lost packet, mark
        it as dropped, advance the simulated clock by three RTTs, and
        send no ACK.
    -   Otherwise, send an ACK equal to the packet number and advance
        the simulated clock by one RTT.
8.  When the client closes the connection, print the receiver timeline.
9.  Close the sockets.

## 6. Logic explanation

### A. Loss list

The client asks for the packet numbers to be lost. It checks this list
for each packet before its first send.

The server stores the list in `first_attempt[]`. A value of 1 means that
packet's first arrival must be dropped.

### B. Normal packet

For a packet not marked as lost:

1.  Client sends the packet number.
2.  Server receives it.
3.  Server sends an ACK equal to the packet number.
4.  Client receives the ACK.
5.  Client advances its simulated clock by one RTT.

### C. Lost packet and timeout

For a packet marked as lost:

1.  Client sends the packet.
2.  Server recognizes it as a first attempt and drops it.
3.  Server sends no ACK.
4.  Client advances its simulated clock by `3 × RTT`.
5.  Client retransmits the same packet number.
6.  Server now accepts it because the first-attempt loss flag has been
    cleared.
7.  Server sends the ACK.
8.  Client advances its clock by one RTT.

### D. Timer reporting

The client reports:

-   `Timers started = packets + retransmissions`
-   `Timers expired = retransmissions`
-   `Timeout duration = 3 × RTT`

The receiver maintains its own event and timeout counters for its
timeline.

**Important:** The program does not use a real per-packet timer or wait
for three RTTs in wall-clock time. It advances simulated time variables.
The client decides locally which packet is lost, while the server
independently simulates the same configured first-attempt loss.

## 7. Code explanation

### Client: `arq_client.c`

  -----------------------------------------------------------------------
  Code / statement                    Explanation
  ----------------------------------- -----------------------------------
  `PORT 8080`                         TCP server port.

  `MAX_PACKETS 100`                   Capacity declared for the
                                      lost-packet list.

  `float tp, tt`                      Stores propagation and transmission
                                      times.

  `packets`                           Stores total packet count.

  `lost_count`                        Stores the number of configured
                                      losses.

  `lost[MAX_PACKETS]`                 Stores packet numbers that should
                                      be lost on first arrival.

  `socket(...)`                       Creates a TCP client socket.

  `connect(...)`                      Connects to the server.

  Input `scanf()` calls               Read timing values, packet count,
                                      and lost packet numbers.

  Initial `send()` calls              Send packet count, loss count, loss
                                      list, and timing metadata.

  `2 * (tp + tt)`                     Calculates RTT.

  `current_time = 1`                  Initializes the simulated clock.

  `sent_at[]`, `ack_at[]`,            Store event times for the printed
  `retry_at[]`                        timeline.

  `was_lost[]`                        Records whether each packet was
                                      configured as lost.

  Loss-list loop                      Checks whether the current packet
                                      appears in the user's loss list.

  `send(sock, &packet, ...)`          Sends the packet number.

  Normal-packet `recv()`              Waits for the ACK.

  `timeout = 3 * rtt`                 Calculates the simulated timeout.

  `current_time += timeout`           Advances simulated time to timeout
                                      expiry.

  Second `send()` for lost packet     Retransmits the same packet.

  `retransmissions++`                 Counts the retransmission.

  Final print loop                    Displays packet, timeout,
                                      retransmission, ACK, and total-time
                                      events.
  -----------------------------------------------------------------------

### Server: `arq_server.c`

  -----------------------------------------------------------------------
  Code / statement                    Explanation
  ----------------------------------- -----------------------------------
  `socket(...)`                       Creates the TCP server socket.

  `bind(...)`                         Binds the server to port `8080`.

  `listen(...)`                       Waits for a client.

  `accept(...)`                       Accepts the client connection.

  Initial `recv()` calls              Receive packet count, loss count,
                                      lost packet numbers, `tp`, and
                                      `tt`.

  `2 * (tp + tt)`                     Calculates the RTT used in
                                      receiver-side reporting.

  `first_attempt[] = {0}`             Initializes the first-arrival loss
                                      flags.

  `first_attempt[lost[i]] = 1`        Marks configured packets for one
                                      simulated drop.

  Packet receive loop                 Receives packet numbers until the
                                      client closes.

  `dropped[events]`                   Records whether this arrival was
                                      dropped.

  `first_attempt[packet] == 1`        Detects a packet's first configured
                                      arrival.

  `first_attempt[packet] = 0`         Ensures the same packet will not be
                                      dropped on its retransmission.

  `current_time += 3 * rtt`           Advances the receiver's simulated
                                      time for a timeout.

  `continue`                          Skips ACK transmission for a
                                      dropped packet.

  `int ack = packet`                  Uses the packet number as the ACK
                                      number.

  `send(..., &ack, ...)`              Sends the ACK.

  Final print loop                    Displays sent/retransmitted,
                                      dropped/accepted, and ACK events.

  `close(...)`                        Closes the client and server
                                      sockets.
  -----------------------------------------------------------------------

## 8. Communication flow

1.  Start the server.
2.  Start the client and enter `tp`, `tt`, packet count, and lost packet
    numbers.
3.  Client sends the configuration to the server.
4.  Client sends packet 1.
5.  If packet 1 is not marked lost, server ACKs it and client proceeds.
6.  If a packet is marked lost, server drops its first arrival without
    ACK.
7.  Client simulates timeout expiry and retransmits the same packet.
8.  Server accepts the retransmission and sends its ACK.
9.  Client proceeds to the next packet.
10. After all packets are processed, client closes the connection;
    server prints its event timeline and exits.

## 9. Example dry run

Assume:

-   `tp = 2 ms`
-   `tt = 1 ms`
-   Number of packets = 3
-   Lost packet list contains packet 2.

RTT:

`RTT = 2 × (2 + 1) = 6 ms`

Timeout:

`3 × RTT = 18 ms`

Starting time is `1 ms`.

    Packet First attempt   Simulated behavior
  -------- --------------- ------------------------------------------------------
         1 Not lost        Send, receive ACK after 6 ms
         2 Lost            Send, wait 18 ms, retransmit, receive ACK after 6 ms
         3 Not lost        Send, receive ACK after 6 ms

Timeline according to the client's clock:

-   Packet 1 sent at 1 ms; ACK received at 7 ms.
-   Packet 2 sent at 7 ms; timeout expires at 25 ms; retransmitted at 25
    ms; ACK received at 31 ms.
-   Packet 3 sent at 31 ms; ACK received at 37 ms.

Total simulated transmission time:

`37 - 1 = 36 ms`

## 10. Expected output format (illustrative)

Client:

``` text
Enter propogation time (tp): 2
Enter transmission time (tt): 1
Enter number of packets: 3
Enter number of lost packets: 1
Enter lost packet numbers:
2

========== COMPLETE PROCESS (SENDER) ==========
t = 1.00 ms : Packet 1 sent
...
t = 7.00 ms : Packet 2 sent
              Packet 2 lost; no ACK
t = 25.00 ms : Timer expired
t = 25.00 ms : Packet 2 retransmitted
...
Timeout duration        : 18.00 ms
Timers started          : 4
Timers expired          : 1
Total transmission time : 36.00 ms
```

Server:

``` text
Waiting for sender...

========== COMPLETE PROCESS (RECEIVER) ==========
...
Packet 2 dropped; no ACK
...
Packet 2 accepted; ACK 2 sent
...
```

The exact formatting follows the source's print statements.

## 11. Compilation and execution

Compile:

``` bash
gcc arq_server.c -o arq_server
gcc arq_client.c -o arq_client
```

Use two terminals.

Terminal 1:

``` bash
./arq_server
```

Terminal 2:

``` bash
./arq_client
```

Start the server first.

## 12. Important implementation notes

-   The source does not validate `packets`, `lost_count`, or the entered
    lost packet numbers. Values outside the intended range can cause
    invalid array indexing or oversized variable-length arrays.
-   The server uses `first_attempt[MAX_PACKETS]` and indexes it with
    packet numbers. Since packet numbering starts at 1, packet number
    100 would access beyond the last valid index (0 through 99). The
    intended packet range should be constrained or the array should be
    sized for the 1-based index.
-   The server records arrays sized from `2 * packets + 1` and assumes
    the number of receive events will fit.
-   `send()` and `recv()` are used without checking for complete
    transfers. TCP may return fewer bytes than requested.
-   The client does not verify that the received ACK value matches the
    packet number.
-   The program's timeout and timeline are simulated calculations; they
    are not measured wall-clock events. The server advances its own
    simulated clock independently.
-   The loss simulation is coordinated by sending the lost packet list
    to the server; the server drops only the first arrival of each
    listed packet.

## 13. Important concepts to remember

-   ARQ means Automatic Repeat reQuest.
-   Stop-and-Wait permits one outstanding packet at a time.
-   ACK confirms successful receipt.
-   Timeout is used when an ACK does not arrive.
-   Retransmission sends the same packet again.
-   This source uses `RTT = 2 × (tp + tt)`.
-   The configured timeout is `3 × RTT`.

## 14. Memory trick

**Send one packet → Wait for ACK → If lost, timeout → Retransmit same
packet → Receive ACK → Next packet.**
