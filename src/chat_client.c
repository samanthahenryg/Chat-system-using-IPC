#define _POSIX_C_SOURCE 200809L
#include "include/ipc.h"
#include "include/message.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <sys/select.h>

static int sockfd = -1;
static char username[USERNAME_MAX] = {0};
static volatile int running = 1;

void *recv_thread(void *arg) {
    (void)arg;
    message_t m;
    while (running) {
        ssize_t r = recv_all(sockfd, &m, sizeof(m));
        if (r == 0 || r < 0) {
            printf("[SYSTEM] Disconnected from server\n");
            running = 0;
            break;
        }
        // print nicely
        char ts[64];
        timestamp_str(m.timestamp, ts, sizeof(ts));
        if (m.type == MSG_BROADCAST) {
            printf("[%s] %s: %s\n", ts, m.from_user, m.text);
        } else if (m.type == MSG_PRIVATE) {
            printf("[%s] (private) %s -> you: %s\n", ts, m.from_user, m.text);
        } else if (m.type == MSG_JOIN) {
            printf("[SYSTEM] %s joined\n", m.from_user);
        } else if (m.type == MSG_LEAVE) {
            printf("[SYSTEM] %s left\n", m.from_user);
        } else if (m.type == MSG_LIST_RESPONSE) {
            printf("[SYSTEM] Users: %s\n", m.text);
        } else if (m.type == MSG_SERVER_CMD) {
            printf("[SERVER] %s\n", m.text);
        } else {
            printf("[MSG] type=%d from=%s text=%s\n", m.type, m.from_user, m.text);
        }
    }
    return NULL;
}

void send_join() {
    message_t m;
    make_message(&m, MSG_JOIN, username, NULL, "joined");
    send_all(sockfd, &m, sizeof(m));
}

int main(int argc, char *argv[]) {
    const char *socket_path = UNIX_SOCK_PATH;
    if (argc >= 2) {
        strncpy(username, argv[1], USERNAME_MAX-1);
    } else {
        printf("Username: ");
        if (fgets(username, sizeof(username), stdin) == NULL) return 1;
        username[strcspn(username, "\n")] = 0;
    }

    sockfd = client_socket_connect(socket_path);
    if (sockfd < 0) {
        perror("connect");
        return 1;
    }

    // start recv thread
    pthread_t rt;
    pthread_create(&rt, NULL, recv_thread, NULL);

    // send join
    send_join();

    // input loop
    char line[512];
    while (running && fgets(line, sizeof(line), stdin)) {
        line[strcspn(line, "\n")] = 0;
        if (strlen(line) == 0) continue;

        if (strncmp(line, "/help", 5) == 0) {
            printf("Commands:\n  /users\n  /msg <user> <msg>\n  /quit\n");
            continue;
        } else if (strncmp(line, "/users", 6) == 0) {
            message_t m;
            make_message(&m, MSG_LIST_REQUEST, username, NULL, "");
            send_all(sockfd, &m, sizeof(m));
            continue;
        } else if (strncmp(line, "/msg ", 5) == 0) {
            char *p = line + 5;
            char *space = strchr(p, ' ');
            if (!space) { printf("Usage: /msg <user> <message>\n"); continue; }
            *space = 0;
            char *user = p;
            char *txt = space + 1;
            message_t m;
            make_message(&m, MSG_PRIVATE, username, user, txt);
            send_all(sockfd, &m, sizeof(m));
            printf("[You -> %s] %s\n", user, txt);
            continue;
        } else if (strncmp(line, "/quit", 5) == 0) {
            message_t m;
            make_message(&m, MSG_LEAVE, username, NULL, "quit");
            send_all(sockfd, &m, sizeof(m));
            running = 0;
            break;
        } else {
            message_t m;
            make_message(&m, MSG_BROADCAST, username, NULL, line);
            send_all(sockfd, &m, sizeof(m));
        }
    }

    close(sockfd);
    pthread_join(rt, NULL);
    return 0;
}
