# Distance Vector Routing – Client and Server

## 1. Aim

This TCP client-server program accepts a network topology as a cost matrix. The server calculates shortest costs between routers, determines the next hop for each destination, creates a routing table for every router, and sends all tables to the client.

## 2. Files

- `distance_vector_client.c` – reads the number of routers and the cost matrix, then displays the returned routing tables.
- `distance_vector_server.c` – receives the topology, calculates the routes, and returns the routing tables.

## 3. Main concepts

- **Router:** A node in the network. The program labels routers `A`, `B`, `C`, and so on.
- **Cost matrix:** `graph[i][j]` is the direct link cost from router `i` to router `j`.
- **No direct link:** The client is instructed to enter `0` when there is no direct connection.
- **Distance:** Current best-known cost from one router to another.
- **Next hop:** The first router to visit when forwarding toward a destination.
- **INF:** The constant `9999`, used as a marker for unreachable routes.

## 4. Algorithm

### Client algorithm

1. Create a TCP socket.
2. Connect to `127.0.0.1` on port `8080`.
3. Read the number of routers.
4. Read the `n × n` cost matrix.
5. Send `n` and the complete `graph[MAX][MAX]` array.
6. Receive the routing-table text.
7. Add a terminating null character at the received byte count and print the result.
8. Close the socket.

### Server algorithm (as implemented)

1. Create a TCP listening socket, bind to port 8080, listen, and accept one client.
2. Receive the router count and cost matrix.
3. Initialize `distance[i][j]`:
   - `0` for the same router,
   - direct edge cost when `graph[i][j] != 0`,
   - `INF` otherwise.
4. Initialize `nextHop[i][j]`:
   - `i` for the same router,
   - `j` for a direct link,
   - `-1` when no direct link exists.
5. Repeatedly examine every triple `(i, j, k)`.
6. If both `i` to `k` and `k` to `j` are reachable, calculate their combined cost.
7. If the combined cost is smaller than the current `distance[i][j]`, update the distance and set `nextHop[i][j] = nextHop[i][k]`.
8. Repeat complete passes while at least one route changes.
9. Format a routing table for each router, showing destination, cost, and next hop.
10. Print the result on the server and send it to the client.

## 5. Code explanation

### Client – `distance_vector_client.c`

- `MAX` is 10, so the matrix has space for at most 10 routers.
- The client reads `n`, then fills the matrix using nested loops.
- `send()` transmits the integer router count and the full fixed-size matrix.
- `recv()` obtains the text result. The client checks for a non-positive receive result and terminates the buffer with `'\0'`.
- The returned string contains a separate routing table for each router.

### Server – `distance_vector_server.c`

- `distanceVector()` contains the routing calculation.
- `distance[MAX][MAX]` stores the best known path cost for every source/destination pair.
- `nextHop[MAX][MAX]` stores the first hop on the currently best route.
- The `changed` variable controls repetition. It starts at 1 so at least one pass occurs; it becomes 1 again whenever an improved route is found.
- The triple nested loops test paths through intermediate router `k`.
- `sprintf()` formats each row, while `strcat()` appends it to the result buffer.
- The `main()` function handles TCP setup, receives the topology, calls `distanceVector()`, prints the output, sends it, and closes the connection.

## 6. Communication flow

```text
Client                                  Server
  |------ TCP connect ------------------->|
  |------ number of routers ------------->|
  |------ cost matrix ------------------->|
  |                                        | Initialize distances/next hops
  |                                        | Repeatedly improve paths
  |                                        | Build all routing tables
  |<----- routing-table text -------------|
  |------ close --------------------------|
```

## 7. Dry run

Consider three routers with this symmetric cost matrix:

```text
      A  B  C
A     0  2  7
B     2  0  3
C     7  3  0
```

- Direct cost from A to C is 7.
- The route A → B → C costs `2 + 3 = 5`.
- Since 5 is less than 7, the server updates A-to-C distance to 5 and next hop to B.
- Similarly, C reaches A through B with cost 5.
- The resulting routing table for A includes B with cost 2 / next hop B, and C with cost 5 / next hop B.

## 8. Expected output

The server and client display a heading for Distance Vector Routing followed by one routing table per router. Each table contains destination, total cost, and next hop. Unreachable destinations are printed with cost `INF` and next hop `-`.

## 9. Compile and run

```bash
gcc distance_vector_server.c -o server
gcc distance_vector_client.c -o client
```

Run `./server` first in one terminal and `./client` in another. Use no more than 10 routers and enter a consistent cost matrix.

## 10. Important implementation notes

- Although the program labels the calculation **Distance Vector Routing**, its server implementation is a centralized all-pairs relaxation using three nested loops over `i`, `j`, and `k`. This is structurally similar to the Floyd–Warshall shortest-path method; it does not simulate separate routers exchanging vectors with neighbors round by round.
- The program treats a cost of `0` between different routers as “no direct connection.” It therefore cannot represent a genuine zero-cost link.
- The source does not validate that `n` is between 1 and `MAX`, nor does it validate matrix symmetry or non-negative link costs. Enter a valid router count and non-negative costs.
- The result buffer is fixed at 8192 bytes. Large output can exceed it, especially if the router count or labels are not constrained.
- `send()` and `recv()` are single calls. TCP does not preserve application message boundaries, so production code should implement complete read/write loops and a message-length protocol.
- The client and server transmit native C integers and a fixed-size matrix, which is suitable for a matching local build but is not a portable network encoding.

## 11. Memory trick

**Matrix → Initialize → Try every intermediate router → Update lower cost and next hop → Print every router's table.**
