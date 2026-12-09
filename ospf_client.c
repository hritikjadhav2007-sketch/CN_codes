/*
 * OSPF (Open Shortest Path First) - Educational Client
 *
 * The client collects a network topology as a cost matrix and sends it
 * to the OSPF simulation server. The server builds a simplified link-state
 * database and calculates a shortest-path routing table for every router.
 *
 * Build: gcc ospf_client.c -o ospf_client
 * Run:   ./ospf_client
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>

#define PORT 8080
#define MAX_ROUTERS 10
#define BUFFER_SIZE 12000

/* Send all requested bytes, even if send() transfers only part of them. */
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

/* Receive all requested bytes, even if recv() returns a partial block. */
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

int main(void)
{
    int sock;
    struct sockaddr_in serverAddress;
    int n;
    int graph[MAX_ROUTERS][MAX_ROUTERS] = {{0}};
    uint32_t resultLength;
    char result[BUFFER_SIZE + 1];

    sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock < 0) {
        perror("Socket creation failed");
        return 1;
    }

    memset(&serverAddress, 0, sizeof(serverAddress));
    serverAddress.sin_family = AF_INET;
    serverAddress.sin_port = htons(PORT);

    if (inet_pton(AF_INET, "127.0.0.1", &serverAddress.sin_addr) != 1) {
        fprintf(stderr, "Invalid server address.\n");
        close(sock);
        return 1;
    }

    if (connect(sock, (struct sockaddr *)&serverAddress,
                sizeof(serverAddress)) < 0) {
        perror("Connection failed");
        close(sock);
        return 1;
    }

    printf("============================================\n");
    printf("              OSPF CLIENT\n");
    printf("============================================\n");
    printf("Connected to OSPF simulation server.\n");

    printf("\nEnter number of routers (1-%d): ", MAX_ROUTERS);
    if (scanf("%d", &n) != 1 || n < 1 || n > MAX_ROUTERS) {
        printf("Invalid router count.\n");
        close(sock);
        return 1;
    }

    printf("\nEnter the link-cost matrix.\n");
    printf("Use 0 for no direct link and 0 on the diagonal.\n");
    printf("Enter a positive cost for each direct connection.\n\n");

    for (int i = 0; i < n; i++) {
        for (int j = 0; j < n; j++) {
            printf("Cost from %c to %c: ", 'A' + i, 'A' + j);
            if (scanf("%d", &graph[i][j]) != 1 || graph[i][j] < 0) {
                printf("Invalid cost. Costs must be non-negative integers.\n");
                close(sock);
                return 1;
            }
        }
    }

    /*
     * This teaching example uses a fixed-size matrix in the client/server
     * protocol. Both programs are expected to run on compatible machines.
     */
    if (sendAll(sock, &n, sizeof(n)) < 0 ||
        sendAll(sock, graph, sizeof(graph)) < 0) {
        perror("Failed to send topology");
        close(sock);
        return 1;
    }

    printf("\nLink-state topology sent to server.\n");
    printf("Waiting for OSPF routing tables...\n");

    if (recvAll(sock, &resultLength, sizeof(resultLength)) < 0) {
        fprintf(stderr, "Failed to receive result length.\n");
        close(sock);
        return 1;
    }

    resultLength = ntohl(resultLength);
    if (resultLength > BUFFER_SIZE) {
        fprintf(stderr, "Server response is too large.\n");
        close(sock);
        return 1;
    }

    if (recvAll(sock, result, resultLength) < 0) {
        fprintf(stderr, "Failed to receive routing tables.\n");
        close(sock);
        return 1;
    }
    result[resultLength] = '\0';

    printf("\n============================================\n");
    printf("          OSPF ROUTING RESULT\n");
    printf("============================================\n");
    printf("%s", result);

    close(sock);
    return 0;
}
