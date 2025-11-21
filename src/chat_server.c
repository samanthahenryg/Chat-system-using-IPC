#define _POSIX_C_SOURCE 200809L
#include "include/chat.h"
#include "include/ipc.h"
#include "include/message.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <signal.h>
#include <errno.h>

static int server_fd = -1;
static client_t *client_list = NULL;
static pthread_mutex_t list_mutex = PTHREAD_MUTEX_INITIALIZER;
static int next_client_id = 1;
static volatile int running = 1;

/* forward */
void broadcast_message(const message_t *msg);
void remove_client_by_fd(int fd);
void add_client(client_t *c);
void list_users_send(int fd);
void server_shutdown();

/* send message to a single client by fd */
static int send_msg_to_fd(int fd, const message_t *msg) {
    if (fd < 0) return -1;
    if (send_all(fd, msg, sizeof(message_t)) != sizeof(message_t)) return -1;
    return 0;
}

/* find client by username */
client_t *find_client_by_name(const char *name) {
    client_t *cur = client_list;
    while (cur) {
        if (strcmp(cur->username, name) == 0) return cur;
        cur = cur->next;
    }
    return NULL;
}

void add_client(client_t *c) {
    pthread_mutex_lock(&list_mutex);
    c->next = client_list;
    client_list = c;
    pthread_mutex_unlock(&list_mutex);
}

void remove_client_safe(client_t *target) {
    pthread_mutex_lock(&list_mutex);
    client_t **pp = &client_list;
    while (*pp) {
        if (*pp == target) {
            *pp = target->next;
            break;
        }
        pp = &(*pp)->next;
    }
    pthread_mutex_unlock(&list_mutex);
}

/* remove by fd, and close fd */
void remove_client_by_fd(int fd) {
    pthread_mutex_lock(&list_mutex);
    client_t **pp = &client_list;
    while (*pp) {
        if ((*pp)->fd == fd) {
            client_t *to = *pp;
            *pp = to->next;
            close(to->fd);
            free(to);
            break;
        }
        pp = &(*pp)->next;
    }
    pthread_mutex_unlock(&list_mutex);
}

/* send list of users to requester fd */
void list_users_send(int fd) {
    message_t resp;
    resp.type = MSG_LIST_RESPONSE;
    resp.text[0] = 0;
    pthread_mutex_lock(&list_mutex);
    size_t pos = 0;
    client_t *cur = client_list;
    while (cur) {
        size_t need = snprintf(resp.text + pos, MSG_MAX_SIZE - pos, "%s ", cur->username);
        pos += need;
        cur = cur->next;
        if (pos >= MSG_MAX_SIZE-64) break;
    }
    pthread_mutex_unlock(&list_mutex);
    send_msg_to_fd(fd, &resp);
}

/* broadcast to all connected clients */
void broadcast_message(const message_t *msg) {
    pthread_mutex_lock(&list_mutex);
    client_t *cur = client_list;
    while (cur) {
        send_msg_to_fd(cur->fd, msg);
        cur = cur->next;
    }
    pthread_mutex_unlock(&list_mutex);

    /* also send to MQ for logging (best-effort) */
    mq_send_message(MQ_NAME, msg);
}

/* thread to handle a client */
void *client_thread(void *arg) {
    client_t *c = (client_t*)arg;
    message_t m;
    // first message expected: MSG_JOIN with username already set by client, but also accept explicit
    ssize_t r;
    while (running) {
        r = recv_all(c->fd, &m, sizeof(m));
        if (r == 0 || r < 0) {
            // disconnected
            server_log("[INFO] Client '%s' disconnected (fd %d)", c->username, c->fd);
            message_t leave;
            make_message(&leave, MSG_LEAVE, c->username, NULL, "left");
            broadcast_message(&leave);
            remove_client_safe(c);
            close(c->fd);
            free(c);
            return NULL;
        }
        c->last_seen = time(NULL);

        // handle message types
        if (m.type == MSG_JOIN) {
            // client announces username in m.from_user
            strncpy(c->username, m.from_user, USERNAME_MAX-1);
            server_log("[INFO] Client '%s' connected (fd %d)", c->username, c->fd);

            message_t join;
            make_message(&join, MSG_JOIN, c->username, NULL, "joined");
            broadcast_message(&join);
            // reply: server welcome
            message_t welcome;
            make_message(&welcome, MSG_SERVER_CMD, "server", c->username, "Welcome!");
            send_msg_to_fd(c->fd, &welcome);
        } else if (m.type == MSG_BROADCAST) {
            server_log("[MSG] %s -> ALL: %s", m.from_user, m.text);
            broadcast_message(&m);
        } else if (m.type == MSG_PRIVATE) {
            // find recipient
            client_t *target = find_client_by_name(m.to_user);
            if (target) {
                server_log("[MSG] %s -> %s: %s", m.from_user, m.to_user, m.text);
                send_msg_to_fd(target->fd, &m);
            } else {
                message_t err;
                make_message(&err, MSG_SERVER_CMD, "server", m.from_user, "User not found");
                send_msg_to_fd(c->fd, &err);
            }
        } else if (m.type == MSG_LIST_REQUEST) {
            list_users_send(c->fd);
        } else if (m.type == MSG_LEAVE) {
            server_log("[INFO] Client '%s' requested leave", c->username);
            message_t leave;
            make_message(&leave, MSG_LEAVE, c->username, NULL, "left");
            broadcast_message(&leave);
            remove_client_safe(c);
            close(c->fd);
            free(c);
            return NULL;
        } else {
            // other types ignored
        }
    }
    return NULL;
}

/* admin console thread reading stdin for server commands */
void *admin_console(void *arg) {
    char line[512];
    while (running && fgets(line, sizeof(line), stdin)) {
        char *cmd = strtok(line, "\n");
        if (!cmd) continue;
        if (strcmp(cmd, "/list") == 0) {
            pthread_mutex_lock(&list_mutex);
            client_t *cur = client_list;
            printf("Connected users:\n");
            while (cur) {
                printf("  %s (fd %d)\n", cur->username, cur->fd);
                cur = cur->next;
            }
            pthread_mutex_unlock(&list_mutex);
        } else if (strncmp(cmd, "/kick ", 6) == 0) {
            char *user = cmd + 6;
            pthread_mutex_lock(&list_mutex);
            client_t *cur = client_list;
            while (cur) {
                if (strcmp(cur->username, user) == 0) {
                    message_t kick;
                    make_message(&kick, MSG_SERVER_CMD, "server", user, "You are kicked");
                    send_msg_to_fd(cur->fd, &kick);
                    // close and remove later by client thread when it sees closure
                    close(cur->fd);
                    break;
                }
                cur = cur->next;
            }
            pthread_mutex_unlock(&list_mutex);
        } else if (strncmp(cmd, "/broadcast ", 11) == 0) {
            char *txt = cmd + 11;
            message_t s;
            make_message(&s, MSG_BROADCAST, "server", NULL, txt);
            broadcast_message(&s);
        } else if (strcmp(cmd, "/shutdown") == 0) {
            server_log("[SERVER] Shutdown requested via admin console");
            running = 0;
            server_shutdown();
            break;
        } else if (strcmp(cmd, "/stats") == 0) {
            int users = 0;
            pthread_mutex_lock(&list_mutex);
            client_t *cur = client_list;
            while (cur) { users++; cur = cur->next; }
            pthread_mutex_unlock(&list_mutex);
            printf("Active users: %d\n", users);
        } else {
            printf("Unknown command. Available: /list /kick <user> /broadcast <msg> /shutdown /stats\n");
        }
    }
    return NULL;
}

void server_shutdown() {
    // close server socket and all clients
    if (server_fd >= 0) {
        close(server_fd);
        unlink(UNIX_SOCK_PATH);
    }
    pthread_mutex_lock(&list_mutex);
    client_t *cur = client_list;
    while (cur) {
        close(cur->fd);
        cur = cur->next;
    }
    pthread_mutex_unlock(&list_mutex);
    // remove MQ
    mq_close_queue(MQ_NAME);
}

/* main server loop */
int main(int argc, char *argv[]) {
    (void)argc; (void)argv;
    server_log("[SERVER] Chat server starting on socket: %s", UNIX_SOCK_PATH);
    // create MQ queue for logging
    mq_create_queue(MQ_NAME);

    server_fd = server_socket_create(UNIX_SOCK_PATH);
    if (server_fd < 0) {
        perror("server_socket_create");
        return 1;
    }

    pthread_t admin;
    pthread_create(&admin, NULL, admin_console, NULL);

    while (running) {
        int client_fd = server_socket_accept(server_fd);
        if (client_fd < 0) {
            if (errno == EINTR) continue;
            if (!running) break;
            perror("accept");
            continue;
        }
        // create client struct
        client_t *c = calloc(1, sizeof(client_t));
        c->fd = client_fd;
        c->id = __sync_fetch_and_add(&next_client_id, 1);
        c->last_seen = time(NULL);
        c->username[0] = 0;

        add_client(c);

        // start client thread
        pthread_create(&c->thread, NULL, client_thread, c);
    }

    server_shutdown();
    server_log("[SERVER] Stopped");
    return 0;
}
