/*
 * RIP (Routing Information Protocol) - Educational Client
 *
 * Enters a router connectivity matrix and sends it to the RIP simulation
 * server. A value of 1 means a direct link; 0 means no direct link.
 *
 * Build: gcc rip_client.c -o rip_client
 * Run:   ./rip_client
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
#define BUFFER_SIZE 12000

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
    printf("                RIP CLIENT\n");
    printf("============================================\n");
    printf("Connected to RIP simulation server.\n");

    printf("\nEnter number of routers (1-%d): ", MAX_ROUTERS);
    if (scanf("%d", &n) != 1 || n < 1 || n > MAX_ROUTERS) {
        printf("Invalid router count.\n");
        close(sock);
        return 1;
    }

    printf("\nEnter router connectivity matrix.\n");
    printf("1 = direct connection, 0 = no direct connection.\n");
    printf("Enter 0 on the diagonal. RIP uses one hop per direct link.\n\n");

    for (int i = 0; i < n; i++) {
        for (int j = 0; j < n; j++) {
            printf("Link from %c to %c (0/1): ", 'A' + i, 'A' + j);
            if (scanf("%d", &graph[i][j]) != 1 ||
                (graph[i][j] != 0 && graph[i][j] != 1)) {
                printf("Invalid entry. Enter only 0 or 1.\n");
                close(sock);
                return 1;
            }
        }
    }

    if (sendAll(sock, &n, sizeof(n)) < 0 ||
        sendAll(sock, graph, sizeof(graph)) < 0) {
        perror("Failed to send topology");
        close(sock);
        return 1;
    }

    printf("\nNetwork topology sent to server.\n");
    printf("Waiting for RIP routing tables...\n");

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
    printf("             RIP ROUTING RESULT\n");
    printf("============================================\n");
    printf("%s", result);

    close(sock);
    return 0;
}
