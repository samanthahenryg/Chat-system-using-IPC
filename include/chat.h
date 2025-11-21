#ifndef CHAT_H
#define CHAT_H

#include "message.h"
#include <pthread.h>
#include <time.h>

typedef struct client {
    int fd;
    char username[USERNAME_MAX];
    int id;
    time_t last_seen;
    struct client *next;
    pthread_t thread;
} client_t;

/* Server functions */
int start_server(const char *socket_path);
void stop_server(void);

/* Client functions */
int start_client(const char *socket_path, const char *username);

#endif
