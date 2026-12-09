#include<stdio.h>
#include<stdlib.h>
#include<string.h>
#include<unistd.h>
#include<sys/types.h>
#include<sys/socket.h>
#include<netinet/in.h>

int main()
{
    int serversocket, bindstatus;
    char servermessage[256] = "Hello Client and we are connected now";
    char clientmessage[256];

    struct sockaddr_in serveraddress, clientaddress;
    socklen_t clientlen = sizeof(clientaddress);

    // Create UDP socket
    serversocket = socket(AF_INET, SOCK_DGRAM, 0);

    if(serversocket < 0)
    {
        printf("Socket creation failed\n");
        return 0;
    }
    else
    {
        printf("Socket created successfully\n");
    }

    // Server address
    serveraddress.sin_family = AF_INET;
    serveraddress.sin_port = htons(9000);
    serveraddress.sin_addr.s_addr = INADDR_ANY;

    // Bind socket
    bindstatus = bind(serversocket,
                      (struct sockaddr *)&serveraddress,
                      sizeof(serveraddress));

    if(bindstatus < 0)
    {
        printf("Binding failed\n");
        return 0;
    }
    else
    {
        printf("Binding successful\n");
    }

    printf("Waiting for client message...\n");

    // Receive message from client
    recvfrom(serversocket,
             clientmessage,
             sizeof(clientmessage),
             0,
             (struct sockaddr *)&clientaddress,
             &clientlen);

    printf("Client says: %s\n", clientmessage);

    // Send reply to client
    sendto(serversocket,
           servermessage,
           sizeof(servermessage),
           0,
           (struct sockaddr *)&clientaddress,
           clientlen);

    close(serversocket);

    return 0;
}
