#ifndef IPC_H
#define IPC_H

#include "message.h"

/* UNIX domain sockets wrappers */
int server_socket_create(const char *path);
int server_socket_accept(int server_fd);
int client_socket_connect(const char *path);
ssize_t send_all(int fd, const void *buf, size_t len);
ssize_t recv_all(int fd, void *buf, size_t len);

/* POSIX message queue wrappers */
int mq_send_message(const char *mq_name, const message_t *msg);
int mq_receive_message(const char *mq_name, message_t *msg, unsigned int timeout_sec);
int mq_create_queue(const char *mq_name);
int mq_close_queue(const char *mq_name);

#endif
