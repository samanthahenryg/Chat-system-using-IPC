#include "ipc.h"
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>
#include <stdlib.h>
#include <errno.h>
#include <string.h>
#include <stdio.h>
#include <fcntl.h>

/* Create, bind, listen UNIX socket */
int server_socket_create(const char *path) {
    int fd;
    struct sockaddr_un addr;

    unlink(path); // remove existing

    fd = socket(AF_UNIX, SOCK_STREAM, 0);
    if (fd < 0) return -1;

    memset(&addr, 0, sizeof(addr));
    addr.sun_family = AF_UNIX;
    strncpy(addr.sun_path, path, sizeof(addr.sun_path)-1);

    if (bind(fd, (struct sockaddr*)&addr, sizeof(addr)) < 0) {
        close(fd); return -1;
    }
    if (listen(fd, 128) < 0) {
        close(fd); return -1;
    }
    return fd;
}

int server_socket_accept(int server_fd) {
    int client_fd = accept(server_fd, NULL, NULL);
    return client_fd;
}

int client_socket_connect(const char *path) {
    int fd;
    struct sockaddr_un addr;
    fd = socket(AF_UNIX, SOCK_STREAM, 0);
    if (fd < 0) return -1;
    memset(&addr, 0, sizeof(addr));
    addr.sun_family = AF_UNIX;
    strncpy(addr.sun_path, path, sizeof(addr.sun_path)-1);
    if (connect(fd, (struct sockaddr*)&addr, sizeof(addr)) < 0) {
        close(fd); return -1;
    }
    return fd;
}

/* send_all and recv_all ensure full write/read of len bytes */
ssize_t send_all(int fd, const void *buf, size_t len) {
    const char *p = buf;
    size_t total = 0;
    while (total < len) {
        ssize_t sent = send(fd, p + total, len - total, 0);
        if (sent <= 0) {
            if (errno == EINTR) continue;
            return -1;
        }
        total += sent;
    }
    return total;
}

ssize_t recv_all(int fd, void *buf, size_t len) {
    char *p = buf;
    size_t total = 0;
    while (total < len) {
        ssize_t r = recv(fd, p + total, len - total, 0);
        if (r == 0) return 0; // closed
        if (r < 0) {
            if (errno == EINTR) continue;
            return -1;
        }
        total += r;
    }
    return total;
}
