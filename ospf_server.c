/*
 * OSPF (Open Shortest Path First) - Educational Server
 *
 * This is a simplified OSPF-style link-state simulation:
 *   1. Receive the topology (link-state information) from the client.
 *   2. Treat the matrix as the link-state database (LSDB).
 *   3. Run Dijkstra's Shortest Path First (SPF) calculation for each router.
 *   4. Build a routing table containing destination, total cost and next hop.
 *
 * It demonstrates the central OSPF ideas, but it is not a complete OSPF
 * protocol implementation (no Hello packets, neighbor state machine,
 * LSA flooding, areas, DR/BDR election, or packet authentication).
 *
 * Build: gcc ospf_server.c -o ospf_server
 * Run:   ./ospf_server
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <stdint.h>

#define PORT 8080
#define MAX_ROUTERS 10
#define INF 999999
#define RESULT_SIZE 12000

static int sendAll(int sock, const void *data, size_t length)
{
    const char *ptr = (const char *)data;
    size_t sent = 0;

    while (sent < length) {
        ssize_t n = send(sock, ptr + sent, length - sent, 0);
        if (n <= 0)
            return -1;
        sent += (size_t)n;
    }
    return 0;
}

static int recvAll(int sock, void *data, size_t length)
{
    char *ptr = (char *)data;
    size_t received = 0;

    while (received < length) {
        ssize_t n = recv(sock, ptr + received, length - received, 0);
        if (n <= 0)
            return -1;
        received += (size_t)n;
    }
    return 0;
}

/* Return the unvisited router with the smallest tentative distance. */
static int findMinimum(int distance[], int visited[], int n)
{
    int minimum = INF;
    int index = -1;

    for (int i = 0; i < n; i++) {
        if (!visited[i] && distance[i] < minimum) {
            minimum = distance[i];
            index = i;
        }
    }
    return index;
}

/*
 * Run Dijkstra's SPF algorithm from one source.
 * nextHop[destination] stores the first router after source on the route.
 */
static void runSPF(int graph[MAX_ROUTERS][MAX_ROUTERS], int n, int source,
                   int distance[], int nextHop[])
{
    int visited[MAX_ROUTERS] = {0};

    for (int i = 0; i < n; i++) {
        distance[i] = INF;
        nextHop[i] = -1;
    }

    distance[source] = 0;
    nextHop[source] = source;

    for (int count = 0; count < n; count++) {
        int u = findMinimum(distance, visited, n);

        if (u == -1)
            break;

        visited[u] = 1;

        for (int v = 0; v < n; v++) {
            if (!visited[v] && graph[u][v] > 0 &&
                distance[u] != INF &&
                distance[u] + graph[u][v] < distance[v]) {

                distance[v] = distance[u] + graph[u][v];
                if (u == source)
                    nextHop[v] = v;
                else
                    nextHop[v] = nextHop[u];
            }
        }
    }
}

static int buildRoutingTables(int graph[MAX_ROUTERS][MAX_ROUTERS],
                              int n, char *result, size_t capacity)
{
    size_t used = 0;
    int distance[MAX_ROUTERS];
    int nextHop[MAX_ROUTERS];

    int written = snprintf(result, capacity,
        "OSPF - LINK STATE ROUTING (SIMULATION)\n"
        "============================================\n"
        "The server uses the received topology as its link-state database.\n"
        "SPF (Dijkstra) is run independently for each router.\n");
    if (written < 0 || (size_t)written >= capacity)
        return -1;
    used = (size_t)written;

    for (int source = 0; source < n; source++) {
        runSPF(graph, n, source, distance, nextHop);

        written = snprintf(result + used, capacity - used,
            "\nRouting Table for Router %c\n"
            "--------------------------------------------\n"
            "%-15s %-12s %-12s\n",
            'A' + source, "Destination", "Cost", "Next Hop");
        if (written < 0 || (size_t)written >= capacity - used)
            return -1;
        used += (size_t)written;

        for (int destination = 0; destination < n; destination++) {
            char line[160];
            int lineLength;

            if (destination == source) {
                lineLength = snprintf(line, sizeof(line),
                    "%-15c %-12d %-12c\n",
                    'A' + destination, 0, '-');
            } else if (distance[destination] == INF) {
                lineLength = snprintf(line, sizeof(line),
                    "%-15c %-12s %-12s\n",
                    'A' + destination, "INF", "No route");
            } else {
                lineLength = snprintf(line, sizeof(line),
                    "%-15c %-12d %-12c\n",
                    'A' + destination, distance[destination],
                    'A' + nextHop[destination]);
            }

            if (lineLength < 0 || (size_t)lineLength >= sizeof(line) ||
                (size_t)lineLength >= capacity - used)
                return -1;

            memcpy(result + used, line, (size_t)lineLength);
            used += (size_t)lineLength;
            result[used] = '\0';
        }
    }

    return (int)used;
}

int main(void)
{
    int serverSocket, clientSocket;
    struct sockaddr_in serverAddress, clientAddress;
    socklen_t clientLength = sizeof(clientAddress);
    int opt = 1;
    int n;
    int graph[MAX_ROUTERS][MAX_ROUTERS] = {{0}};
    char result[RESULT_SIZE];
    uint32_t networkLength;

    serverSocket = socket(AF_INET, SOCK_STREAM, 0);
    if (serverSocket < 0) {
        perror("Socket creation failed");
        return 1;
    }

    setsockopt(serverSocket, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    memset(&serverAddress, 0, sizeof(serverAddress));
    serverAddress.sin_family = AF_INET;
    serverAddress.sin_addr.s_addr = INADDR_ANY;
    serverAddress.sin_port = htons(PORT);

    if (bind(serverSocket, (struct sockaddr *)&serverAddress,
             sizeof(serverAddress)) < 0) {
        perror("Bind failed");
        close(serverSocket);
        return 1;
    }

    if (listen(serverSocket, 5) < 0) {
        perror("Listen failed");
        close(serverSocket);
        return 1;
    }

    printf("============================================\n");
    printf("              OSPF SERVER\n");
    printf("============================================\n");
    printf("Waiting for client on port %d...\n", PORT);

    clientSocket = accept(serverSocket, (struct sockaddr *)&clientAddress,
                          &clientLength);
    if (clientSocket < 0) {
        perror("Accept failed");
        close(serverSocket);
        return 1;
    }

    printf("Client connected.\n");

    if (recvAll(clientSocket, &n, sizeof(n)) < 0 ||
        n < 1 || n > MAX_ROUTERS) {
        fprintf(stderr, "Invalid or missing router count.\n");
        close(clientSocket);
        close(serverSocket);
        return 1;
    }

    if (recvAll(clientSocket, graph, sizeof(graph)) < 0) {
        fprintf(stderr, "Failed to receive topology matrix.\n");
        close(clientSocket);
        close(serverSocket);
        return 1;
    }

    /* Reject negative link costs; zero means no direct link. */
    for (int i = 0; i < n; i++) {
        for (int j = 0; j < n; j++) {
            if (graph[i][j] < 0) {
                fprintf(stderr, "Negative link cost received.\n");
                close(clientSocket);
                close(serverSocket);
                return 1;
            }
        }
    }

    printf("Received topology for %d routers.\n", n);
    printf("Building link-state database and running SPF...\n");

    int resultLength = buildRoutingTables(graph, n, result, sizeof(result));
    if (resultLength < 0) {
        fprintf(stderr, "Could not build routing tables: output buffer full.\n");
        close(clientSocket);
        close(serverSocket);
        return 1;
    }

    printf("\n%s\n", result);

    networkLength = htonl((uint32_t)resultLength);
    if (sendAll(clientSocket, &networkLength, sizeof(networkLength)) < 0 ||
        sendAll(clientSocket, result, (size_t)resultLength) < 0) {
        perror("Failed to send routing tables");
    } else {
        printf("OSPF routing tables sent to client.\n");
    }

    close(clientSocket);
    close(serverSocket);
    return 0;
}
