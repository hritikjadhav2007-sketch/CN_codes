/* TCP file sender: sends exactly four files in one session.
 * Usage: ./tcp_file_client <server-ip> <text-file> <audio-file> <video-file> <script-file>
 * Example: ./tcp_file_client 192.168.1.10 notes.txt song.mp3 clip.mp4 task.py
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
#include <unistd.h>

#define DEFAULT_PORT 5000
#define BUF_SIZE 4096
#define FILE_COUNT 4

static uint64_t host_to_network64(uint64_t value) {
    uint32_t high = htonl((uint32_t)(value >> 32));
    uint32_t low = htonl((uint32_t)value);
    return ((uint64_t)low << 32) | high;
}

static int send_all(int fd, const void *buf, size_t len) {
    size_t done = 0;
    while (done < len) {
        ssize_t n = send(fd, (const char *)buf + done, len - done, 0);
        if (n < 0) { if (errno == EINTR) continue; return -1; }
        done += (size_t)n;
    }
    return 0;
}
static int send_file(int sock, const char *path) {
    struct stat st;
    if (stat(path, &st) < 0 || !S_ISREG(st.st_mode)) { perror(path); return -1; }
    FILE *fp = fopen(path, "rb");
    if (!fp) { perror(path); return -1; }
    const char *name = strrchr(path, '/');
    name = name ? name + 1 : path;
    uint32_t name_len = (uint32_t)strlen(name);
    uint32_t net_name_len = htonl(name_len);
    uint64_t net_size = host_to_network64((uint64_t)st.st_size);
    if (name_len == 0 || send_all(sock, &net_name_len, sizeof net_name_len) ||
        send_all(sock, name, name_len) || send_all(sock, &net_size, sizeof net_size)) {
        fclose(fp); return -1;
    }
    unsigned char buffer[BUF_SIZE];
    size_t n;
    while ((n = fread(buffer, 1, sizeof buffer, fp)) > 0) {
        if (send_all(sock, buffer, n) != 0) { fclose(fp); return -1; }
    }
    if (ferror(fp)) { perror("fread"); fclose(fp); return -1; }
    fclose(fp);
    printf("Sent: %s (%llu bytes)\n", path, (unsigned long long)st.st_size);
    return 0;
}
int main(int argc, char **argv) {
    if (argc != 6) {
        fprintf(stderr, "Usage: %s <server-ip> <text-file> <audio-file> <video-file> <script-file>\n", argv[0]);
        return 1;
    }
    int sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock < 0) { perror("socket"); return 1; }
    struct sockaddr_in server;
    memset(&server, 0, sizeof server);
    server.sin_family = AF_INET; server.sin_port = htons(DEFAULT_PORT);
    if (inet_pton(AF_INET, argv[1], &server.sin_addr) != 1) { fprintf(stderr, "Invalid server IP\n"); close(sock); return 1; }
    if (connect(sock, (struct sockaddr *)&server, sizeof server) < 0) { perror("connect"); close(sock); return 1; }
    for (int i = 0; i < FILE_COUNT; ++i) {
        if (send_file(sock, argv[i + 2]) != 0) { fprintf(stderr, "Transfer failed.\n"); close(sock); return 1; }
    }
    printf("All four files sent successfully.\n");
    shutdown(sock, SHUT_WR);
    close(sock);
    return 0;
}
