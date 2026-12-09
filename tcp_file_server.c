/* TCP file receiver: receives four files in one session.
 * Usage: ./tcp_file_server [port]
 * Protocol: filename length, filename, file size, then file bytes.
 */
#include <arpa/inet.h>
#include <errno.h>
#include <netinet/in.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

#define DEFAULT_PORT 5000
#define NAME_MAX_LEN 256
#define BUF_SIZE 4096
#define FILE_COUNT 4

static int recv_all(int fd, void *buf, size_t len) {
    size_t done = 0;
    while (done < len) {
        ssize_t n = recv(fd, (char *)buf + done, len - done, 0);
        if (n == 0) return 0;
        if (n < 0) { if (errno == EINTR) continue; return -1; }
        done += (size_t)n;
    }
    return 1;
}
static uint64_t network_to_host64(uint64_t value) {
    uint32_t high = ntohl((uint32_t)(value >> 32));
    uint32_t low = ntohl((uint32_t)value);
    return ((uint64_t)low << 32) | high;
}
static int receive_file(int client, int index) {
    uint32_t net_name_len;
    uint64_t net_size;
    if (recv_all(client, &net_name_len, sizeof net_name_len) != 1) return -1;
    uint32_t name_len = ntohl(net_name_len);
    if (name_len == 0 || name_len >= NAME_MAX_LEN) return -1;

    char name[NAME_MAX_LEN];
    if (recv_all(client, name, name_len) != 1) return -1;
    name[name_len] = '\0';
    /* Strip directory components: save only the basename. */
    char *base = strrchr(name, '/');
    if (base) memmove(name, base + 1, strlen(base + 1) + 1);
    base = strrchr(name, '\\');
    if (base) memmove(name, base + 1, strlen(base + 1) + 1);
    if (name[0] == '\0' || strcmp(name, ".") == 0 || strcmp(name, "..") == 0) return -1;

    if (recv_all(client, &net_size, sizeof net_size) != 1) return -1;
    uint64_t remaining = network_to_host64(net_size);
    char output[NAME_MAX_LEN + 32];
    snprintf(output, sizeof output, "received_%d_%s", index + 1, name);
    FILE *fp = fopen(output, "wb");
    if (!fp) { perror("fopen"); return -1; }

    unsigned char buffer[BUF_SIZE];
    while (remaining > 0) {
        size_t want = remaining > sizeof buffer ? sizeof buffer : (size_t)remaining;
        int r = recv_all(client, buffer, want);
        if (r != 1) { fclose(fp); return -1; }
        if (fwrite(buffer, 1, want, fp) != want) { perror("fwrite"); fclose(fp); return -1; }
        remaining -= want;
    }
    fclose(fp);
    printf("Received: %s\n", output);
    return 0;
}
int main(int argc, char **argv) {
    int port = argc > 1 ? atoi(argv[1]) : DEFAULT_PORT;
    int server = socket(AF_INET, SOCK_STREAM, 0);
    if (server < 0) { perror("socket"); return 1; }
    int yes = 1; setsockopt(server, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof yes);
    struct sockaddr_in addr;
    memset(&addr, 0, sizeof addr);
    addr.sin_family = AF_INET; addr.sin_addr.s_addr = htonl(INADDR_ANY); addr.sin_port = htons((uint16_t)port);
    if (bind(server, (struct sockaddr *)&addr, sizeof addr) < 0 || listen(server, 5) < 0) {
        perror("bind/listen"); close(server); return 1;
    }
    printf("TCP file server listening on port %d...\n", port);
    int client = accept(server, NULL, NULL);
    if (client < 0) { perror("accept"); close(server); return 1; }
    for (int i = 0; i < FILE_COUNT; ++i) {
        if (receive_file(client, i) != 0) {
            fprintf(stderr, "Transfer failed while receiving file %d.\n", i + 1);
            close(client); close(server); return 1;
        }
    }
    printf("All four files received successfully.\n");
    close(client); close(server);
    return 0;
}
