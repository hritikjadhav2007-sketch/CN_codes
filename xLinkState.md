# Link State Routing – Client and Server

## 1. Aim

This TCP client-server program models Link State Routing using Dijkstra's shortest-path algorithm. The client sends the number of routers, a cost matrix, and a source router. The server calculates the minimum cost from that source to every other router, reconstructs each path, and sends the routing result back.

## 2. Files

- `link_state_client.c` – reads the network topology and source router, sends them to the server, and displays the result.
- `link_state_server.c` – receives the topology, runs Dijkstra's algorithm, reconstructs paths, and returns the result.

## 3. Main concepts

- **Link state:** Each router is modeled as part of a known network topology.
- **Graph:** Routers are vertices and links are edges.
- **Cost matrix:** `graph[u][v]` stores the direct link cost.
- **Source router:** The router from which shortest paths are calculated.
- **Dijkstra's algorithm:** Repeatedly chooses the unvisited vertex with the smallest tentative distance and relaxes its outgoing edges.
- **Parent array:** Stores the previous router on the best path so the complete path can be printed.

## 4. Algorithm

### Client algorithm

1. Create a TCP socket and connect to `127.0.0.1:8080`.
2. Read the number of routers.
3. Read the `n × n` cost matrix; enter `0` where there is no direct connection.
4. Display router labels (`A = 0`, `B = 1`, etc.) and read the source router number.
5. Send the router count, full cost matrix, and source index.
6. Receive the result text, add a null terminator, and print it.
7. Close the socket.

### Server algorithm

1. Create a TCP listening socket, bind to port 8080, listen, and accept one client.
2. Receive the router count, matrix, and source index.
3. Initialize all distances to `INF`, all visited flags to 0, and all parents to -1.
4. Set the source distance to 0.
5. Repeat up to `n - 1` times:
   - Call `findMin()` to select the unvisited router with the smallest known distance.
   - Stop if no reachable unvisited router remains.
   - Mark the selected router as visited.
   - Examine each neighbor. If an edge exists and going through the selected router gives a smaller distance, update the distance and parent.
6. For each destination other than the source:
   - If its distance is `INF`, report no path.
   - Otherwise call `printPath()` to reconstruct the route from parent links.
7. Print the result on the server, send it to the client, and close the sockets.

## 5. Code explanation

### Client – `link_state_client.c`

- `MAX` is 10, so the graph array supports at most 10 routers.
- The client uses nested loops to read the cost matrix.
- It prints the mapping from letters to numeric indices before asking for the source.
- Three `send()` calls transfer `n`, the complete matrix, and `source`.
- `recv()` obtains the text result. The client checks the returned byte count and appends `'\0'` before printing.

### Server – `link_state_server.c`

- `findMin(distance, visited, n)` scans all routers and returns the index of the unvisited router with the smallest distance below `INF`. It returns `-1` if none is reachable.
- `dijkstra()` initializes `distance[]`, `visited[]`, and `parent[]`.
- `distance[source] = 0` starts the calculation at the selected router.
- The relaxation condition checks that the neighbor is unvisited, the matrix entry is not zero, the current router is reachable, and the new route is cheaper.
- `parent[v] = u` records how the best route to `v` was reached.
- `printPath()` recursively follows parent links back to the source, then appends routers in source-to-destination order.
- The server's `main()` function receives the data, calls Dijkstra, prints the formatted report, sends it, and closes the connection.

## 6. Communication flow

```text
Client                                  Server
  |------ TCP connect ------------------->|
  |------ router count ------------------>|
  |------ cost matrix -------------------->|
  |------ source router index ----------->|
  |                                        | Initialize Dijkstra arrays
  |                                        | Select minimum unvisited router
  |                                        | Relax adjacent routes
  |                                        | Reconstruct shortest paths
  |<----- costs and paths ----------------|
  |------ close --------------------------|
```

## 7. Dry run

Use three routers and select A (index 0) as the source:

```text
      A  B  C
A     0  4  10
B     4  0  2
C    10  2  0
```

- Initially, distances are A=0, B=INF, C=INF.
- From A, the server discovers B with cost 4 and C with cost 10.
- It next selects B (cost 4).
- Through B, the route to C costs `4 + 2 = 6`, which is less than 10.
- The server updates C to cost 6 and records B as C's parent.
- `printPath()` reconstructs the route A → B → C.

## 8. Expected output

The report is headed `LINK STATE ROUTING` and `DIJKSTRA ALGORITHM`. It identifies the source router and lists each other router with its minimum cost and shortest path. Unreachable routers are shown with cost `INF` and `No path`.

## 9. Compile and run

```bash
gcc link_state_server.c -o server
gcc link_state_client.c -o client
```

Run `./server` first, then `./client` in another terminal. Use no more than 10 routers and enter the source as a zero-based index shown by the client.

## 10. Important implementation notes

- Dijkstra's algorithm requires non-negative edge weights. The program does not validate that costs are non-negative.
- A matrix entry of `0` means no direct edge (except the diagonal, which represents the router itself). The program cannot model a zero-cost link between distinct routers.
- The client does not validate `n` or `source`. `n` must be between 1 and 10, and `source` must be between 0 and `n - 1`; invalid values can cause out-of-bounds array access on the server.
- The implementation is a centralized simulation: the server receives the whole topology and computes paths from one selected source. It does not implement the complete distributed link-state protocol (neighbor discovery, link-state advertisements, flooding, or database synchronization).
- `printPath()` is recursive and appends into fixed-size character arrays. The small `MAX` limit keeps intended examples short, but robust code should still check buffer capacity.
- TCP transfers are made with single `send()`/`recv()` calls. A production implementation should handle partial transfers and define a clear message format.

## 11. Memory trick

**Choose source → Set source cost to 0 → Pick nearest unvisited → Relax neighbors → Follow parents to print paths.**
