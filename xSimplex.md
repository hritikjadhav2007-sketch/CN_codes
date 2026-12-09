# Simplex Stop-and-Wait Protocol (TCP)

## 1. Aim

To demonstrate a Simplex Stop-and-Wait style packet transfer using TCP
sockets. The client sends packets one at a time and waits for an
acknowledgement (ACK) for each packet before sending the next one. The
program also calculates a simulated round-trip time.

## 2. Files

-   `simplex_client(1).c` -- connects to the server, accepts timing
    values and packet count, sends packets, and receives ACKs.
-   `simplex_server(1).c` -- waits for a client, receives the packet
    count and packets, and sends an ACK for each packet.

Both programs use TCP on port `8080`. The client connects to
`127.0.0.1`; the server listens on all available network interfaces.

## 3. Algorithm

### Client algorithm

1.  Create a TCP socket.
2.  Set the server address to `127.0.0.1` and port `8080`.
3.  Connect to the server.
4.  Read propagation time (`tp`), transmission time (`tt`), and number
    of packets.
5.  Send the packet count to the server.
6.  Calculate round-trip time: `RTT = 2 × (tp + tt)`.
7.  Set the starting simulated time to `1`.
8.  For each packet:
    -   Set the packet number.
    -   Display its sending time.
    -   Send the packet.
    -   Wait for its ACK.
    -   Add one RTT to the simulated current time.
    -   Display the ACK and time taken.
9.  Display final time and total time.
10. Close the socket.

### Server algorithm

1.  Create a TCP socket.
2.  Configure the server address and port.
3.  Bind the socket to port `8080`.
4.  Listen for a connection.
5.  Accept the client connection.
6.  Receive the number of packets.
7.  Repeat for the specified number of packets:
    -   Receive a packet number.
    -   Display the received packet.
    -   Set the ACK number equal to the packet number.
    -   Send the ACK to the client.
8.  Close the client and server sockets.

## 4. Logic explanation

### Stop-and-Wait idea

Only one packet is outstanding at a time. The client sends packet 1 and
waits for ACK 1. Only after receiving that ACK does it send packet 2.
This repeats until all packets have been handled.

### Timing calculation

The client uses:

`RTT = 2 × (tp + tt)`

where:

-   `tp` = propagation time in one direction.
-   `tt` = transmission time used by the program.
-   `RTT` = calculated round-trip time.

The client starts its simulated clock at `1 ms`. After each ACK, it adds
one RTT to `current_time`.

**Important:** These are simulated timing calculations. The program does
not sleep for the calculated duration or measure actual network latency.
The server simply echoes each packet number as its ACK.

## 5. Code explanation

### Client: `simplex_client(1).c`

  --------------------------------------------------------------------------
  Code / statement                       Explanation
  -------------------------------------- -----------------------------------
  `#include <stdio.h>`                   Provides `printf()` and `scanf()`.

  `#include <stdlib.h>`                  Provides `exit()`.

  `#include <unistd.h>`                  Provides `close()`.

  `#include <arpa/inet.h>`               Provides socket address and
                                         byte-order functions.

  `#define PORT 8080`                    Defines the TCP port.

  `socket(AF_INET, SOCK_STREAM, 0)`      Creates an IPv4 TCP socket.

  `if (sock < 0)`                        Checks whether socket creation
                                         failed.

  `server_addr.sin_family = AF_INET`     Selects IPv4.

  `htons(PORT)`                          Converts the port to network byte
                                         order.

  `inet_addr("127.0.0.1")`               Uses the local machine as the
                                         server.

  `connect(...)`                         Establishes the TCP connection.

  `scanf("%f", &tp)`                     Reads propagation time.

  `scanf("%f", &tt)`                     Reads transmission time.

  `scanf("%d", &packets)`                Reads the number of packets.

  `send(sock, &packets, ...)`            Sends the packet count first.

  `2 * (tp + tt)`                        Calculates the program's RTT value.

  `float current_time = 1`               Initializes the simulated clock.

  `for (int i = 1; i <= packets; i++)`   Processes packets in sequence.

  `int packet = i`                       Uses the loop number as the packet
                                         number.

  `send(sock, &packet, ...)`             Sends one packet to the server.

  `recv(sock, &ack, ...)`                Waits for the corresponding ACK.

  `current_time += rtt`                  Advances the simulated time by one
                                         RTT.

  `close(sock)`                          Closes the connection.
  --------------------------------------------------------------------------

### Server: `simplex_server(1).c`

  --------------------------------------------------------------------------
  Code / statement                       Explanation
  -------------------------------------- -----------------------------------
  `socket(AF_INET, SOCK_STREAM, 0)`      Creates a TCP socket.

  `server_addr.sin_family = AF_INET`     Selects IPv4.

  `htons(PORT)`                          Sets port `8080` in network byte
                                         order.

  `INADDR_ANY`                           Allows connections addressed to any
                                         local interface.

  `bind(...)`                            Attaches the socket to the chosen
                                         port.

  `listen(server_fd, 5)`                 Marks the socket as a listening
                                         socket.

  `accept(...)`                          Accepts an incoming client
                                         connection.

  `recv(..., &packets, ...)`             Receives the packet count.

  `for (int i = 1; i <= packets; i++)`   Receives the expected number of
                                         packets.

  `recv(..., &packet, ...)`              Receives one packet number.

  `int ack = packet`                     Makes the ACK number equal to the
                                         packet number.

  `send(..., &ack, ...)`                 Sends the ACK to the client.

  `close(client_fd)`                     Closes the connected client socket.

  `close(server_fd)`                     Closes the listening socket.
  --------------------------------------------------------------------------

## 6. Communication flow

1.  Server creates, binds, and listens on port `8080`.
2.  Client creates a socket and connects to `127.0.0.1:8080`.
3.  Client sends the packet count.
4.  Client sends packet 1.
5.  Server receives packet 1 and sends ACK 1.
6.  Client receives ACK 1 and updates its simulated time.
7.  The same exchange repeats for each remaining packet.
8.  Both programs close their sockets.

## 7. Example dry run

Assume:

-   Propagation time `tp = 2 ms`
-   Transmission time `tt = 1 ms`
-   Number of packets = `3`

RTT:

`RTT = 2 × (2 + 1) = 6 ms`

Starting simulated time = `1 ms`.

    Packet   Send time   ACK receive time shown by client
  -------- ----------- ----------------------------------
         1        1 ms                               7 ms
         2        7 ms                              13 ms
         3       13 ms                              19 ms

After the third ACK, `current_time` is `19 ms`. The program prints total
time as `19 - 1 = 18 ms`.

## 8. Expected output (illustrative)

Client:

``` text
enter propogation time: 2
enter transmission time: 1
enter number of packets:3
rtt= 2*(tp + tt)
rtt= 2*(2.00 + 1.00) = 6.00

packet 1
  sending packet 1 at 1.00 ms
 ack 1 received at 7.00
  time taken = 6.00

packet 2
  sending packet 2 at 7.00 ms
 ack 2 received at 13.00
  time taken = 6.00

packet 3
  sending packet 3 at 13.00 ms
 ack 3 received at 19.00
  time taken = 6.00

start:1 ms
final time: 19.00
total time : 18.00
```

Server:

``` text
waiting for sender
sender connected.

no. of packets = 3

received packet 1
ack 1 sent
received packet 2
ack 2 sent
received packet 3
ack 3 sent
```

Exact spacing may vary slightly according to the source's print
statements.

## 9. Compilation and execution

Open two terminals in the directory containing the source files.

Compile:

``` bash
gcc "simplex_server(1).c" -o simplex_server
gcc "simplex_client(1).c" -o simplex_client
```

Terminal 1 -- start server:

``` bash
./simplex_server
```

Terminal 2 -- start client:

``` bash
./simplex_client
```

Start the server before the client.

## 10. Important concepts to remember

-   `SOCK_STREAM` means TCP.
-   `bind()` assigns the server socket to a local address and port.
-   `listen()` waits for connection requests.
-   `accept()` creates the connected socket used for communication.
-   `connect()` is called by the client.
-   `send()` transmits data.
-   `recv()` receives data.
-   Stop-and-Wait sends the next packet only after receiving the current
    packet's ACK.
-   In this program, ACK is an echoed packet number, not a separately
    calculated sequence or control frame.

## 11. Memory trick

**Create → Connect → Count → Send one → Wait for ACK → Update time →
Repeat → Close.**

For the server: **Create → Bind → Listen → Accept → Receive → ACK →
Close.**
