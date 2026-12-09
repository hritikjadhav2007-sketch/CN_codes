# IP Address Classification – Client and Server

## 1. Aim

This TCP client-server program accepts an IPv4 address from the client. The server validates the dotted-decimal octets, identifies the address class (A, B, C, D, or E), prepares information about that class, and sends the result back.

## 2. Files

- `class_client.c` – reads an IP address, sends it to the server, and displays the response.
- `class_server.c` – receives and validates the IP address, classifies it, and returns the information.

## 3. Main concepts

- **IPv4 address:** Four decimal octets separated by dots, such as `192.168.1.10`.
- **TCP socket:** A connection-oriented communication endpoint.
- **IP class:** The program determines the class from the first octet.
- **Network ID / Host ID:** In the classful model, these identify the network and the host within it.
- **Broadcast:** An address used to send to all hosts in a network. The server also prints the limited broadcast address `255.255.255.255`.

## 4. Class ranges used by the program

| Class | First octet | Purpose / treatment in this program |
|---|---:|---|
| A | 1–126 | Network ID 8 bits, Host ID 24 bits |
| B | 128–191 | Network ID 16 bits, Host ID 16 bits |
| C | 192–223 | Network ID 24 bits, Host ID 8 bits |
| D | 224–239 | Multicast; network/host split is not applicable |
| E | 240–255 | Experimental; network/host split is not applicable |

The server uses the first octet to choose the class. It also prints a class-specific range, network ID, directed broadcast, and host count for A–C.

## 5. Algorithm

### Client algorithm

1. Create a TCP socket using `socket(AF_INET, SOCK_STREAM, 0)`.
2. Set the server address to `127.0.0.1` and port `8080`.
3. Connect using `connect()`.
4. Read an IP address from the user.
5. Send the IP buffer using `send()`.
6. Receive the classification text using `recv()`.
7. Print the response.
8. Close the socket.

### Server algorithm

1. Create a TCP listening socket.
2. Set `SO_REUSEADDR` so the port can be reused more easily after a previous run.
3. Bind to port `8080` on `INADDR_ANY`.
4. Call `listen()` and wait in `accept()` for one client.
5. Receive the IP string.
6. Use `sscanf()` to extract four octets.
7. Reject the input if four integers cannot be extracted or any octet is outside 0–255.
8. Check the first octet:
   - 1–126: Class A
   - 128–191: Class B
   - 192–223: Class C
   - 224–239: Class D
   - otherwise: Class E
9. Format the corresponding information in `result`.
10. Send the result and close both sockets.

## 6. Code explanation

### Client – `class_client.c`

- `socket()` creates the TCP endpoint.
- `server.sin_family`, `server.sin_port`, and `server.sin_addr.s_addr` describe the server.
- `inet_addr("127.0.0.1")` selects the local machine.
- `connect()` establishes the TCP connection.
- `scanf("%49s", ip)` reads the address without overflowing the 50-byte array.
- `send(sock, ip, sizeof(ip), 0)` sends the fixed-size IP buffer.
- `memset()` clears the result buffer before `recv()`.
- `printf()` displays the text returned by the server.

### Server – `class_server.c`

- `socket()`, `bind()`, `listen()`, and `accept()` create and accept the connection.
- `INADDR_ANY` makes the server listen on its available network interfaces.
- `recv()` obtains the IP string.
- `sscanf(ip, "%d.%d.%d.%d", ...)` extracts the four numeric octets.
- The range check ensures every extracted octet is between 0 and 255.
- The `if / else if` chain selects the class and `sprintf()` builds the report.
- `send()` returns the report to the client.

## 7. Communication flow

```text
Client                                  Server
  |                                        |
  |------ TCP connect to port 8080 ------>|
  |                                        |
  |------ IP address buffer ------------->|
  |                                        | Validate four octets
  |                                        | Determine class
  |                                        | Build report
  |<----- Classification report ----------|
  |                                        |
  |------ close --------------------------|
```

## 8. Dry run

Input:

```text
Enter IP address: 192.168.1.10
```

- The server extracts `a = 192`, `b = 168`, `c = 1`, `d = 10`.
- All four octets are within 0–255.
- The first octet, 192, lies in 192–223.
- The server selects Class C.
- It reports 24 network-ID bits, 8 host-ID bits, network ID `192.168.1.0`, and directed broadcast `192.168.1.255`.

## 9. Expected output

The client displays an IP information report containing the entered address, class, network/host bit counts (for A–C), the class range, network ID, directed broadcast, and limited broadcast. For D and E, it reports their multicast or experimental purpose and marks the network/host fields as not applicable.

## 10. Compile and run

Open two terminals in the directory containing both files.

```bash
gcc class_server.c -o server
gcc class_client.c -o client
```

Terminal 1:

```bash
./server
```

Terminal 2:

```bash
./client
```

The server must be started first. Both programs use port `8080`.

## 11. Important implementation notes

- This is a **classful educational classifier**, not a modern CIDR/prefix-based network calculator.
- The server checks that four integer octets can be read and that each is in range. The `sscanf()` pattern does not fully enforce strict dotted-decimal syntax or reject every possible trailing character.
- The printed network counts are exactly the formulas in the source: Class A uses `2^7`, Class B uses `2^16`, and Class C uses `2^24`. The latter two do not account for the fixed leading class bits in the usual classful count calculation, and the Class A value does not subtract reserved network numbers. Treat these figures as the program's output, not as a complete modern allocation reference.
- The client and server send/receive fixed-size buffers in single `send()`/`recv()` calls. TCP is a byte stream, so a robust production program should loop until the intended number of bytes has been transferred and check return values.
- The source sends native C buffer contents and does not define a portable application-level message format.

## 12. Memory trick

**Client sends IP → Server checks octets → First octet decides class → Server sends class report.**
