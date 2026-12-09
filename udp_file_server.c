/* UDP file receiver with stop-and-wait ACKs.
 * Receives four files per client session: script, text, audio, video.
 * Usage: ./udp_file_server [port]
 */
#include <arpa/inet.h>
#include <netinet/in.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

#define DEFAULT_PORT 5001
#define MAX_NAME 256
#define CHUNK 1024
#define FILES 4
#define DATA 1
#define END 2

static int recv_packet(int s, unsigned char *buf, size_t cap, struct sockaddr_in *peer, socklen_t *plen) {
    return (int)recvfrom(s, buf, cap, 0, (struct sockaddr *)peer, plen);
}
int main(int argc, char **argv) {
    int port = argc > 1 ? atoi(argv[1]) : DEFAULT_PORT;
    int s = socket(AF_INET, SOCK_DGRAM, 0);
    if (s < 0) { perror("socket"); return 1; }
    struct sockaddr_in addr;
    memset(&addr, 0, sizeof addr);
    addr.sin_family = AF_INET; addr.sin_addr.s_addr = htonl(INADDR_ANY); addr.sin_port = htons((uint16_t)port);
    if (bind(s, (struct sockaddr *)&addr, sizeof addr) < 0) { perror("bind"); close(s); return 1; }
    printf("UDP file server listening on port %d...\n", port);

    for (int f = 0; f < FILES; ++f) {
        unsigned char packet[1200];
        struct sockaddr_in peer; socklen_t plen = sizeof peer;
        int n;
        do { n = recv_packet(s, packet, sizeof packet, &peer, &plen); } while (n < 3 || packet[0] != 0);
        unsigned name_len = ((unsigned)packet[1] << 8) | packet[2];
        if (name_len == 0 || name_len >= MAX_NAME || n != (int)(3 + name_len)) { fprintf(stderr, "Bad filename packet\n"); close(s); return 1; }
        unsigned char header_ack = 0;
        sendto(s, &header_ack, 1, 0, (struct sockaddr *)&peer, plen);
        char name[MAX_NAME]; memcpy(name, packet + 3, name_len); name[name_len] = '\0';
        char *b = strrchr(name, '/'); if (b) memmove(name, b + 1, strlen(b + 1) + 1);
        b = strrchr(name, '\\'); if (b) memmove(name, b + 1, strlen(b + 1) + 1);
        if (!name[0] || !strcmp(name, ".") || !strcmp(name, "..")) { fprintf(stderr, "Invalid filename\n"); close(s); return 1; }
        char output[MAX_NAME + 32]; snprintf(output, sizeof output, "udp_received_%d_%s", f + 1, name);
        FILE *fp = fopen(output, "wb");
        if (!fp) { perror("fopen"); close(s); return 1; }
        uint32_t expected = 0;
        for (;;) {
            plen = sizeof peer;
            n = recv_packet(s, packet, sizeof packet, &peer, &plen);
            if (n < 5) continue;
            unsigned type = packet[0];
            uint32_t seq; memcpy(&seq, packet + 1, 4); seq = ntohl(seq);
            if (type == END && seq == expected) {
                unsigned char ack[5] = {END}; uint32_t a = htonl(seq); memcpy(ack + 1, &a, 4);
                sendto(s, ack, sizeof ack, 0, (struct sockaddr *)&peer, plen);
                break;
            }
            if (type == DATA && seq == expected) {
                size_t bytes = (size_t)n - 5;
                if (fwrite(packet + 5, 1, bytes, fp) != bytes) { perror("fwrite"); fclose(fp); close(s); return 1; }
                expected++;
            }
            /* ACK the last contiguous packet; duplicate packets are ACKed again. */
            unsigned char ack[5] = {DATA}; uint32_t a = htonl(expected ? expected - 1 : UINT32_MAX); memcpy(ack + 1, &a, 4);
            sendto(s, ack, sizeof ack, 0, (struct sockaddr *)&peer, plen);
        }
        fclose(fp);
        printf("Received: %s\n", output);
    }
    printf("All four files received.\n");
    close(s);
    return 0;
}
