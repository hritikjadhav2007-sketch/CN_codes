#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>

int main()
{
    int serverSocket, clientSocket, bindStatus;

    char serverMessage[256] = "Hello Client and we are connected now";
    char clientMessage[256];

    struct sockaddr_in serverAddress, clientAddress;
    socklen_t clientLen = sizeof(clientAddress);

    // Create TCP socket
    serverSocket = socket(AF_INET, SOCK_STREAM, 0);

    if (serverSocket < 0)
    {
        printf("Socket creation failed\n");
        return 0;
    }

    printf("Socket created successfully\n");

    // Server address
    serverAddress.sin_family = AF_INET;
    serverAddress.sin_port = htons(9000);
    serverAddress.sin_addr.s_addr = INADDR_ANY;

    // Bind socket
    bindStatus = bind(serverSocket,
                      (struct sockaddr *)&serverAddress,
                      sizeof(serverAddress));

    if (bindStatus < 0)
    {
        printf("Binding failed\n");
        return 0;
    }

    printf("Binding successful\n");

    // Listen for client
    listen(serverSocket, 5);
    printf("Waiting for client...\n");

    // Accept client connection
    clientSocket = accept(serverSocket,
                          (struct sockaddr *)&clientAddress,
                          &clientLen);

    if (clientSocket < 0)
    {
        printf("Connection failed\n");
        return 0;
    }

    printf("Client connected.\n");

    // Receive message
    recv(clientSocket,
         clientMessage,
         sizeof(clientMessage),
         0);

    printf("Client says: %s\n", clientMessage);

    // Send reply
    send(clientSocket,
         serverMessage,
         strlen(serverMessage) + 1,
         0);

    close(clientSocket);
    close(serverSocket);

    return 0;
}
