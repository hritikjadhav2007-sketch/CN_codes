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

    // Create TCP socket
    clientSocket = socket(AF_INET, SOCK_STREAM, 0);

    if (clientSocket < 0)
    {
        printf("Socket creation failed\n");
        return 1;
    }

    printf("Socket created successfully\n");

    // Server address
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(9000);

    inet_pton(AF_INET,
              "127.0.0.1",
              &serverAddr.sin_addr);

    // Connect to server
    if (connect(clientSocket,
                (struct sockaddr *)&serverAddr,
                sizeof(serverAddr)) < 0)
    {
        printf("Connection failed\n");
        return 1;
    }

    printf("Connected to server.\n");

    // Send message
    send(clientSocket,
         clientMessage,
         strlen(clientMessage) + 1,
         0);

    printf("Message sent to server.\n");

    // Receive reply
    recv(clientSocket,
         serverResponse,
         sizeof(serverResponse),
         0);

    printf("Server: %s\n", serverResponse);

    close(clientSocket);

    return 0;
}
