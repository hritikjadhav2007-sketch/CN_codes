#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <netinet/in.h>

int main()
{
    int clientSocket;

    char clientMessage[256] = "Hello Server";
    char serverResponse[256];

    struct sockaddr_in serverAddr;
    socklen_t len = sizeof(serverAddr);

    // Create UDP socket
    clientSocket = socket(AF_INET, SOCK_DGRAM, 0);

    if (clientSocket < 0)
    {
        printf("Socket creation failed\n");
        return 1;
    }

    printf("Socket created successfully\n");

    // Server address
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(9000);

    // Localhost
    inet_pton(AF_INET, "127.0.0.1", &serverAddr.sin_addr);

    // Send message
    sendto(clientSocket,
           clientMessage,
           strlen(clientMessage) + 1,
           0,
           (struct sockaddr *)&serverAddr,
           sizeof(serverAddr));

    printf("Message sent to server.\n");

    // Receive reply
    recvfrom(clientSocket,
             serverResponse,
             sizeof(serverResponse),
             0,
             (struct sockaddr *)&serverAddr,
             &len);

    printf("Server: %s\n", serverResponse);

    close(clientSocket);

    return 0;
}
