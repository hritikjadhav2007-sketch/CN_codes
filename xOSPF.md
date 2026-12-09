# OSPF (Open Shortest Path First) – Client and Server

## 1. Aim

This program demonstrates the main idea behind OSPF, a link-state routing protocol. The client enters a network topology as a link-cost matrix and sends it to the server. The server treats that topology as a simplified Link-State Database (LSDB), runs Dijkstra's Shortest Path First (SPF) algorithm from every router, creates a routing table for each router, and sends the tables back to the client.

**Important:** This is an educational OSPF-style simulation. It demonstrates link-state topology information and SPF route calculation. It is not a complete standards-compliant OSPF protocol implementation.

## 2. Files

- `ospf_client.c` – accepts the number of routers and their link-cost matrix, sends the topology, and displays the routing tables.
- `ospf_server.c` – receives the topology, builds the simulated LSDB, runs SPF for each router, and returns the routing tables.

## 3. Main concepts

### OSPF

OSPF stands for **Open Shortest Path First**. It is an Interior Gateway Protocol (IGP) that uses link-state information to calculate routes within an autonomous system.

### Link-state database (LSDB)

The LSDB represents the topology information known to an OSPF router. In this program, the matrix received from the client acts as a simplified shared topology database.

### Cost

Each direct link has a cost. Dijkstra's algorithm selects a path with the lowest total cost. In this program, a matrix value of `0` between two different routers means there is no direct link.

### SPF (Shortest Path First)

OSPF uses Dijkstra's algorithm to calculate a shortest-path tree. This program runs the calculation separately for every router so that it can display a routing table for each one.

### Next hop

The next hop is the first router a packet should be forwarded to when travelling from the source router toward a destination.

## 4. Algorithm

### Client algorithm

1. Create a TCP socket.
2. Connect to the server at `127.0.0.1`, port `8080`.
3. Read the number of routers (between 1 and 10).
4. Read the link-cost matrix.
5. Send the router count and the complete matrix to the server.
6. Receive the length of the server's result.
7. Receive the routing-table text and display it.
8. Close the socket.

### Server algorithm

1. Create a TCP socket.
2. Bind it to port `8080`, listen, and accept one client.
3. Receive and validate the number of routers.
4. Receive the cost matrix and reject negative link costs.
5. Treat the matrix as the simplified link-state database.
6. For each router, run Dijkstra's SPF algorithm:
   - Set all distances to infinity.
   - Set the source router's distance to zero.
   - Select the unvisited router with the smallest tentative distance.
   - Mark it as visited.
   - Examine its neighbors and update any route with a lower total cost.
   - Record the first hop for every improved route.
   - Continue until no reachable unvisited router remains.
7. Generate a routing table for each router.
8. Send the result length and routing-table text to the client.
9. Close the sockets.

## 5. Code explanation

### Client – `ospf_client.c`

- `socket()` creates the TCP socket.
- `inet_pton()` converts the server IP address `127.0.0.1` into network address form.
- `connect()` establishes the TCP connection.
- The client reads `n`, the number of routers, and stores the link costs in `graph[MAX_ROUTERS][MAX_ROUTERS]`.
- `sendAll()` repeatedly calls `send()` until all requested bytes are transferred.
- The client sends the router count and the full matrix.
- It receives a 32-bit result length, converts it from network byte order using `ntohl()`, receives that many bytes, adds a null terminator, and prints the result.

### Server – `ospf_server.c`

- `socket()`, `bind()`, `listen()`, and `accept()` set up the TCP server.
- `SO_REUSEADDR` allows the port to be reused more easily after a previous run.
- `recvAll()` ensures the requested number of bytes is received before processing the data.
- `findMinimum()` finds the unvisited router with the lowest tentative distance.
- `runSPF()` performs Dijkstra's algorithm for one source router. It maintains:
  - `distance[]` – lowest known cost from the source.
  - `visited[]` – whether a router has been finalized.
  - `parent[]` – predecessor information for the current shortest route.
  - `nextHop[]` – first router after the source on the route.
- `buildRoutingTables()` calls `runSPF()` once for every router and formats the routing tables.
- The server sends the result length followed by the result text.

## 6. Communication flow

```text
Client                                      Server
  |                                            |
  |--------- TCP connection ----------------->|
  |                                            |
  |--------- Number of routers -------------->|
  |--------- Link-cost matrix ---------------->|
  |                                            | Validate input
  |                                            | Build simulated LSDB
  |                                            | Run Dijkstra SPF
  |                                            | Build routing tables
  |<-------- Result length --------------------|
  |<-------- Routing-table text ---------------|
  |                                            |
  |--------- Close connection ----------------|
```

## 7. Dry run

Consider this three-router topology:

```text
       A   B   C
A      0   2   8
B      2   0   3
C      8   3   0
```

Assume the server is calculating the routing table for router A.

1. Initial distances: A = 0, B = INF, C = INF.
2. Start at A. The direct costs give B = 2 and C = 8.
3. The smallest unvisited distance is B = 2, so select B.
4. Check the route from A to C through B: `2 + 3 = 5`.
5. Since 5 is less than the previous cost 8, update C to 5.
6. The first hop from A toward C is B.
7. The final routes from A are:
   - A to A: cost 0.
   - A to B: cost 2, next hop B.
   - A to C: cost 5, next hop B.

The server repeats this calculation with B and C as the source routers.

## 8. Expected output

The client displays a section for every router, for example:

```text
Routing Table for Router A
--------------------------------------------
Destination     Cost         Next Hop
A               0            -
B               2            B
C               5            B
```

The actual output depends on the topology entered. If a router cannot be reached from a source, its cost is shown as `INF` and its next hop as `No route`.

## 9. Compile and run

Open two terminals in the folder containing the two C files.

Compile the server:

```bash
gcc ospf_server.c -o ospf_server
```

Compile the client:

```bash
gcc ospf_client.c -o ospf_client
```

Start the server first:

```bash
./ospf_server
```

Then start the client in the second terminal:

```bash
./ospf_client
```

Both programs use TCP port `8080`. If another program is already using that port, stop it or change the `PORT` constant in both files.

## 10. Important implementation notes

- The program supports a maximum of 10 routers.
- Enter `0` on the diagonal and `0` when there is no direct connection. Enter a positive integer for a direct link cost.
- Dijkstra's algorithm assumes non-negative link costs. The programs reject negative values.
- The example accepts a directed cost matrix. If the network is intended to have equal-cost links in both directions, enter a symmetric matrix.
- This simulation runs SPF centrally on the server for every router. A real OSPF network has routers independently build and synchronize their LSDBs.
- A real OSPF implementation includes additional mechanisms such as Hello packets, neighbor discovery and adjacency formation, Link-State Advertisements (LSAs), LSA flooding, areas, designated-router election on some network types, and protocol-specific packet handling. Those mechanisms are not implemented here.
- The client and server exchange native C integers and a fixed-size matrix. This is suitable for a matching educational client and server build, but a production protocol should define portable field encodings and byte order for every transmitted value.
- The server handles one client connection and then exits. It is intended for a simple lab demonstration, not a multi-client service.

## 11. Memory trick

**OSPF = Link-state information → LSDB → Dijkstra SPF → Shortest-path tree → Routing table.**
