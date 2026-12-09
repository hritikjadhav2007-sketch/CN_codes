/*
 * RIP (Routing Information Protocol) - Educational Server
 *
 * This program simulates the distance-vector update process used by RIP.
 * Each direct link has a metric of one hop. The server repeatedly exchanges
 * the routers' current distance-vector information in synchronous rounds
 * until no route improves.
 *
 * RIP metric: hop count
 * Maximum usable metric: 15
 * Metric 16: unreachable
 *
 * Build: gcc rip_server.c -o rip_server
 * Run:   ./rip_server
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
#define RIP_INFINITY 16
#define RIP_MAX_HOPS 15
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

/*
 * Distance-vector / Bellman-Ford update.
 *
 * distance[i][d] is router i's current metric to destination d.
 * nextHop[i][d] is the neighbor used first to reach d.
 *
 * A separate next-round table is used so that each round uses the previous
 * round's advertised vectors, similar to routers exchanging vectors.
 */
static int runRIP(int graph[MAX_ROUTERS][MAX_ROUTERS], int n,
                  int distance[MAX_ROUTERS][MAX_ROUTERS],
                  int nextHop[MAX_ROUTERS][MAX_ROUTERS])
{
    int changed = 0;

    for (int i = 0; i < n; i++) {
        for (int d = 0; d < n; d++) {
            if (i == d) {
                distance[i][d] = 0;
                nextHop[i][d] = i;
            } else if (graph[i][d] == 1) {
                distance[i][d] = 1;
                nextHop[i][d] = d;
            } else {
                distance[i][d] = RIP_INFINITY;
                nextHop[i][d] = -1;
            }
        }
    }

    /*
     * At most n-1 useful link relaxations are needed for a simple shortest
     * path. Stop early when an entire round makes no changes.
     */
    for (int round = 0; round < n - 1; round++) {
        int newDistance[MAX_ROUTERS][MAX_ROUTERS];
        int newNextHop[MAX_ROUTERS][MAX_ROUTERS];
        int roundChanged = 0;

        memcpy(newDistance, distance, sizeof(newDistance));
        memcpy(newNextHop, nextHop, sizeof(newNextHop));

        for (int router = 0; router < n; router++) {
            for (int neighbor = 0; neighbor < n; neighbor++) {
                if (graph[router][neighbor] != 1)
                    continue;

                for (int destination = 0; destination < n; destination++) {
                    if (destination == router)
                        continue;

                    if (distance[neighbor][destination] == RIP_INFINITY)
                        continue;

                    int candidate = 1 + distance[neighbor][destination];

                    /* RIP treats metrics above 15 as unreachable. */
                    if (candidate <= RIP_MAX_HOPS &&
                        candidate < newDistance[router][destination]) {
                        newDistance[router][destination] = candidate;
                        newNextHop[router][destination] = neighbor;
                        roundChanged = 1;
                    }
                }
            }
        }

        memcpy(distance, newDistance, sizeof(newDistance));
        memcpy(nextHop, newNextHop, sizeof(newNextHop));

        if (!roundChanged)
            break;

        changed = 1;
    }

    return changed;
}

static int buildRoutingTables(int n,
                              int distance[MAX_ROUTERS][MAX_ROUTERS],
                              int nextHop[MAX_ROUTERS][MAX_ROUTERS],
                              char *result, size_t capacity)
{
    size_t used = 0;

    int written = snprintf(result, capacity,
        "RIP - DISTANCE VECTOR ROUTING (SIMULATION)\n"
        "============================================\n"
        "Metric: hop count | Maximum usable metric: 15 | 16: unreachable\n"
        "Routers exchange distance vectors in repeated update rounds.\n");

    if (written < 0 || (size_t)written >= capacity)
        return -1;
    used = (size_t)written;

    for (int router = 0; router < n; router++) {
        written = snprintf(result + used, capacity - used,
            "\nRouting Table for Router %c\n"
            "------------------------------------------------\n"
            "%-15s %-12s %-12s\n",
            'A' + router, "Destination", "Hop Count", "Next Hop");

        if (written < 0 || (size_t)written >= capacity - used)
            return -1;
        used += (size_t)written;

        for (int destination = 0; destination < n; destination++) {
            char line[160];
            int lineLength;

            if (router == destination) {
                lineLength = snprintf(line, sizeof(line),
                    "%-15c %-12d %-12c\n",
                    'A' + destination, 0, '-');
            } else if (distance[router][destination] >= RIP_INFINITY) {
                lineLength = snprintf(line, sizeof(line),
                    "%-15c %-12s %-12s\n",
                    'A' + destination, "16 (INF)", "No route");
            } else {
                lineLength = snprintf(line, sizeof(line),
                    "%-15c %-12d %-12c\n",
                    'A' + destination,
                    distance[router][destination],
                    'A' + nextHop[router][destination]);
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
    int distance[MAX_ROUTERS][MAX_ROUTERS];
    int nextHop[MAX_ROUTERS][MAX_ROUTERS];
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
    printf("                RIP SERVER\n");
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
        fprintf(stderr, "Failed to receive connectivity matrix.\n");
        close(clientSocket);
        close(serverSocket);
        return 1;
    }

    for (int i = 0; i < n; i++) {
        for (int j = 0; j < n; j++) {
            if ((graph[i][j] != 0 && graph[i][j] != 1) ||
                (i == j && graph[i][j] != 0)) {
                fprintf(stderr, "Invalid connectivity matrix received.\n");
                close(clientSocket);
                close(serverSocket);
                return 1;
            }
        }
    }

    printf("Received topology for %d routers.\n", n);
    printf("Running RIP distance-vector updates...\n");

    runRIP(graph, n, distance, nextHop);

    int resultLength = buildRoutingTables(n, distance, nextHop,
                                          result, sizeof(result));
    if (resultLength < 0) {
        fprintf(stderr, "Could not build routing tables.\n");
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
        printf("RIP routing tables sent to client.\n");
    }

    close(clientSocket);
    close(serverSocket);
    return 0;
}
