#ifndef MESSAGE_H
#define MESSAGE_H

#include <time.h>

#define MSG_MAX_SIZE 256
#define USERNAME_MAX 32
#define MQ_NAME "/chat_log_mq"
#define UNIX_SOCK_PATH "/tmp/chat.sock"

typedef enum {
    MSG_JOIN = 1,
    MSG_LEAVE,
    MSG_BROADCAST,
    MSG_PRIVATE,
    MSG_LIST_REQUEST,
    MSG_LIST_RESPONSE,
    MSG_PING,
    MSG_PONG,
    MSG_SERVER_CMD
} message_type_t;

typedef struct {
    message_type_t type;
    char from_user[USERNAME_MAX];
    char to_user[USERNAME_MAX];
    char text[MSG_MAX_SIZE];
    time_t timestamp;
    int client_id; // optional
} message_t;

#endif
