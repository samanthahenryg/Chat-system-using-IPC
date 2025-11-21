#define _GNU_SOURCE
#include "ipc.h"
#include "message.h"
#include <mqueue.h>
#include <string.h>
#include <stdio.h>
#include <errno.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <time.h>
#include <stdlib.h>

/* Create MQ with sufficient msgsize */
int mq_create_queue(const char *mq_name) {
    struct mq_attr attr;
    attr.mq_flags = 0;
    attr.mq_maxmsg = 64;
    attr.mq_msgsize = sizeof(message_t);
    attr.mq_curmsgs = 0;
    mqd_t mq = mq_open(mq_name, O_CREAT | O_RDWR, 0666, &attr);
    if (mq == (mqd_t)-1) return -1;
    mq_close(mq);
    return 0;
}

int mq_send_message(const char *mq_name, const message_t *msg) {
    mqd_t mq = mq_open(mq_name, O_WRONLY | O_NONBLOCK);
    if (mq == (mqd_t)-1) {
        // try to create
        if (errno == ENOENT) mq_create_queue(mq_name);
        mq = mq_open(mq_name, O_WRONLY | O_NONBLOCK);
        if (mq == (mqd_t)-1) return -1;
    }
    int r = mq_send(mq, (const char*)msg, sizeof(message_t), 0);
    mq_close(mq);
    return (r == 0) ? 0 : -1;
}

/* Blocking receive with optional timeout in seconds (0 => blocking) */
int mq_receive_message(const char *mq_name, message_t *msg, unsigned int timeout_sec) {
    mqd_t mq = mq_open(mq_name, O_RDONLY);
    if (mq == (mqd_t)-1) return -1;
    ssize_t r;
    if (timeout_sec == 0) {
        r = mq_receive(mq, (char*)msg, sizeof(message_t), NULL);
    } else {
        struct timespec ts;
        clock_gettime(CLOCK_REALTIME, &ts);
        ts.tv_sec += timeout_sec;
        r = mq_timedreceive(mq, (char*)msg, sizeof(message_t), NULL, &ts);
    }
    mq_close(mq);
    return (r == sizeof(message_t)) ? 0 : -1;
}

int mq_close_queue(const char *mq_name) {
    // unlink the queue name
    mq_unlink(mq_name);
    return 0;
}
