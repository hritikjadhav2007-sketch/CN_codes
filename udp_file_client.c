/* UDP file sender with stop-and-wait ACKs.
 * Usage: ./udp_file_client <server-ip> <script-file> <text-file> <audio-file> <video-file>
 * Example: ./udp_file_client 192.168.1.10 program.py notes.txt song.mp3 clip.mp4
 */
#include <arpa/inet.h>
#include <errno.h>
#include <netinet/in.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <unistd.h>

#define DEFAULT_PORT 5001
#define CHUNK 1024
#define DATA 1
#define END 2
#define RETRIES 10

static int send_wait_ack(int s, const unsigned char *packet, size_t plen, uint32_t wanted,
                         const struct sockaddr_in *server, socklen_t slen, unsigned char expected_type) {
    for (int tries = 0; tries < RETRIES; ++tries) {
        if (sendto(s, packet, plen, 0, (const struct sockaddr *)server, slen) < 0) return -1;
        struct timeval tv = {1, 0};
        setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof tv);
        unsigned char ack[64]; struct sockaddr_in from; socklen_t flen = sizeof from;
        int n = (int)recvfrom(s, ack, sizeof ack, 0, (struct sockaddr *)&from, &flen);
        if (n == 5 && ack[0] == expected_type) {
            uint32_t seq; memcpy(&seq, ack + 1, 4);
            if (ntohl(seq) == wanted) return 0;
        }
    }
    fprintf(stderr, "No ACK received for sequence %u\n", wanted);
    return -1;
}
static int send_file(int s, const struct sockaddr_in *server, const char *path) {
    struct stat st;
    if (stat(path, &st) < 0 || !S_ISREG(st.st_mode)) { perror(path); return -1; }
    FILE *fp = fopen(path, "rb"); if (!fp) { perror(path); return -1; }
    const char *name = strrchr(path, '/'); name = name ? name + 1 : path;
    size_t nl = strlen(name);
    if (nl == 0 || nl > 250) { fprintf(stderr, "Filename too long\n"); fclose(fp); return -1; }
    unsigned char header[260]; header[0] = 0; header[1] = (unsigned char)(nl >> 8); header[2] = (unsigned char)nl;
    memcpy(header + 3, name, nl);
    socklen_t slen = sizeof *server;
    /* Filename packet is repeated until a simple header ACK arrives. */
    int header_ok = 0;
    for (int tries = 0; tries < RETRIES && !header_ok; ++tries) {
        sendto(s, header, nl + 3, 0, (const struct sockaddr *)server, slen);
        unsigned char ack[8]; struct sockaddr_in from; socklen_t flen = sizeof from;
        struct timeval tv = {1, 0}; setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof tv);
        int n = (int)recvfrom(s, ack, sizeof ack, 0, (struct sockaddr *)&from, &flen);
        /* Receiver starts data phase; zero-length ACK is the header confirmation. */
        if (n == 1 && ack[0] == 0) header_ok = 1;
    }
    if (!header_ok) {
        /* The receiver protocol uses an explicit header ACK; see server below. */
        fprintf(stderr, "No filename acknowledgement; check server version.\n");
        fclose(fp); return -1;
    }
    unsigned char packet[5 + CHUNK]; uint32_t seq = 0; size_t nread;
    while ((nread = fread(packet + 5, 1, CHUNK, fp)) > 0) {
        packet[0] = DATA; uint32_t net = htonl(seq); memcpy(packet + 1, &net, 4);
        if (send_wait_ack(s, packet, nread + 5, seq, server, slen, DATA) != 0) { fclose(fp); return -1; }
        seq++;
    }
    if (ferror(fp)) { perror("fread"); fclose(fp); return -1; }
    fclose(fp);
    packet[0] = END; uint32_t net = htonl(seq); memcpy(packet + 1, &net, 4);
    return send_wait_ack(s, packet, 5, seq, server, slen, END);
}
int main(int argc, char **argv) {
    if (argc != 6) {
        fprintf(stderr, "Usage: %s <server-ip> <script-file> <text-file> <audio-file> <video-file>\n", argv[0]);
        return 1;
    }
    int s = socket(AF_INET, SOCK_DGRAM, 0); if (s < 0) { perror("socket"); return 1; }
    struct sockaddr_in server; memset(&server, 0, sizeof server);
    server.sin_family = AF_INET; server.sin_port = htons(DEFAULT_PORT);
    if (inet_pton(AF_INET, argv[1], &server.sin_addr) != 1) { fprintf(stderr, "Invalid server IP\n"); close(s); return 1; }
    for (int i = 0; i < 4; ++i) {
        if (send_file(s, &server, argv[i + 2]) != 0) { close(s); return 1; }
        printf("Sent: %s\n", argv[i + 2]);
    }
    printf("All four files sent.\n"); close(s); return 0;
}
