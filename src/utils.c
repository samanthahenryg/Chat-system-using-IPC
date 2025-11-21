#include "message.h"
#include <stdio.h>
#include <time.h>
#include <string.h>

void timestamp_str(time_t t, char *buf, size_t len) {
    struct tm tm;
    localtime_r(&t, &tm);
    strftime(buf, len, "%Y-%m-%d %H:%M:%S", &tm);
}

/* simple logger to stdout and to file /tmp/chat_server.log */
void server_log(const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    char buf[1024];
    vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);

    FILE *f = fopen("/tmp/chat_server.log", "a");
    if (f) {
        time_t now = time(NULL);
        char ts[64];
        timestamp_str(now, ts, sizeof(ts));
        fprintf(f, "[%s] %s\n", ts, buf);
        fclose(f);
    }
    // also print to stdout
    printf("%s\n", buf);
}
