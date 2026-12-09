# RIP (Routing Information Protocol) – Client and Server

## 1. Aim

This program demonstrates RIP using the Distance Vector Routing approach and Bellman-Ford style updates. The client enters a network topology as a router connectivity matrix. The server initializes each router's distance vector, repeatedly exchanges route information with neighboring routers in simulation rounds, and produces a routing table for every router.

## 2. Files

- `rip_client.c` – reads the router count and connectivity matrix, sends the topology, and displays the returned routing tables.
- `rip_server.c` – receives the topology, performs distance-vector updates, and sends the routing tables to the client.

## 3. Main concepts

### RIP

RIP stands for **Routing Information Protocol**. It is an Interior Gateway Protocol that uses the distance-vector approach. Routers share information about the destinations they can reach with neighboring routers.

### Distance vector

A distance vector is a router's list of known destinations and the metric (distance) required to reach each destination.

### Bellman-Ford update

A router considers whether it can reach a destination more cheaply through a neighbor:

`Cost(router, destination) = link cost to neighbor + neighbor's advertised cost to destination`

If the new cost is smaller, the router updates its route and next hop.

### RIP hop-count metric

RIP uses hop count:
- Directly connected destination: 1 hop.
- Maximum usable metric: 15 hops.
- Metric 16: destination is considered unreachable.

This program models every direct link as one hop. The matrix uses `1` for a direct link and `0` for no direct link.

## 4. Algorithm

### Client algorithm

1. Create a TCP socket.
2. Connect to the server at `127.0.0.1`, port `8080`.
3. Read the number of routers (1 to 10).
4. Read the connectivity matrix. Enter 1 for a direct link and 0 for no direct link.
5. Send the router count and the fixed-size matrix to the server.
6. Receive the result length and routing-table text.
7. Display the routing tables.
8. Close the socket.

### Server algorithm

1. Create a TCP socket, bind to port 8080, listen, and accept a client.
2. Receive and validate the router count and connectivity matrix.
3. Initialize each router's distance vector:
   - Distance to itself = 0.
   - Distance to a directly connected neighbor = 1.
   - Distance to every other destination = 16 (unreachable).
4. Set the next hop to the directly connected neighbor for direct routes.
5. Perform repeated distance-vector update rounds:
   - Each router examines each directly connected neighbor.
   - It reads the neighbor's previous-round distance to every destination.
   - It adds one hop for the link to that neighbor.
   - If the candidate metric is smaller, update the route and next hop.
   - Copy the new vectors into the current vectors after the round.
6. Stop when a round makes no changes or after at most `n - 1` rounds.
7. Generate a routing table for every router.
8. Send the result length and routing-table text to the client.
9. Close the connection.

## 5. Code explanation

### Client – `rip_client.c`

- `socket()` creates a TCP socket.
- `inet_pton()` converts `127.0.0.1` into the address structure format.
- `connect()` establishes the connection to the server.
- The client reads `n`, the number of routers, and stores the network connections in `graph[MAX_ROUTERS][MAX_ROUTERS]`.
- `sendAll()` makes sure the full router count and matrix are transmitted.
- The client receives the result length, converts it from network byte order using `ntohl()`, receives the full result, and displays it.

### Server – `rip_server.c`

- `socket()`, `bind()`, `listen()`, and `accept()` create the TCP server.
- `recvAll()` receives the complete requested data.
- `runRIP()` performs the distance-vector calculation.
- `distance[i][d]` stores router `i`'s current hop count to destination `d`.
- `nextHop[i][d]` stores the neighbor router used first to reach destination `d`.
- The server uses separate `newDistance` and `newNextHop` arrays during each round. This means all routers in one round use the previous round's advertised vectors.
- A route is updated when `1 + distance[neighbor][destination]` is smaller than the router's current metric and no greater than 15.
- `buildRoutingTables()` formats one table per router.
- The server sends the length of the result followed by the result text.

## 6. Communication flow

```text
Client                                      Server
  |                                            |
  |--------- TCP connection ----------------->|
  |--------- Number of routers -------------->|
  |--------- Connectivity matrix ------------>|
  |                                            | Initialize distance vectors
  |                                            | Exchange vectors in rounds
  |                                            | Apply Bellman-Ford update
  |                                            | Build routing tables
  |<-------- Result length --------------------|
  |<-------- Routing-table text ---------------|
  |--------- Close connection ----------------|
```

## 7. Dry run

Consider three routers connected in a line:

```text
      A  B  C
A     0  1  0
B     1  0  1
C     0  1  0
```

Initial distance vectors:

- Router A: A = 0, B = 1, C = 16
- Router B: A = 1, B = 0, C = 1
- Router C: A = 16, B = 1, C = 0

During an update round:
- A learns that B can reach C with cost 1. A adds its one-hop link to B: `1 + 1 = 2`. A updates its route to C to 2 hops, next hop B.
- C learns that B can reach A with cost 1. C updates its route to A to 2 hops, next hop B.
- B already has direct routes to A and C, each with cost 1.

A later round makes no further improvements, so the algorithm stops.

Final routing table for A:

```text
Destination     Hop Count    Next Hop
A               0            -
B               1            B
C               2            B
```

## 8. Expected output

The server and client display a routing table for each router. Each table contains:
- Destination router
- Hop-count metric
- Next-hop router

A destination that cannot be reached, or whose metric is 16, is displayed as `16 (INF)` with next hop `No route`.

## 9. Compile and run

Open two terminals in the folder containing the files.

Compile the server:

```bash
gcc rip_server.c -o rip_server
```

Compile the client:

```bash
gcc rip_client.c -o rip_client
```

Start the server first:

```bash
./rip_server
```

Then start the client in the second terminal:

```bash
./rip_client
```

Both programs use TCP port `8080`.

## 10. Important implementation notes

- This is a classroom simulation of RIP's distance-vector update principle, not a complete implementation of the RIP protocol.
- The program uses hop count only. It does not use arbitrary link weights.
- The program models up to 10 routers.
- A direct link is represented by 1 and no direct link by 0. For an undirected topology, enter a symmetric matrix.
- RIP's maximum usable hop count is 15. A metric of 16 represents an unreachable destination.
- The server performs synchronous update rounds centrally. Real RIP routers exchange periodic and triggered routing updates with neighboring routers over the network.
- The implementation does not include RIP timers, periodic advertisements, route aging, timeout/garbage collection, split horizon, route poisoning, triggered updates, or UDP-based RIP message formats.
- The client and server exchange native C integers and a fixed-size matrix. They are intended to be built compatibly for the same lab environment.
- The server handles one client and exits after returning the routing tables.

## 11. Memory trick

**RIP = Distance Vector → Share routes with neighbors → Add one hop → Keep the lower metric → 16 means unreachable.**
