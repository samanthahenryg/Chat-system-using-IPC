#include "message.h"
#include <string.h>
#include <time.h>

/* helper to create a message_t */
void make_message(message_t *m, message_type_t type, const char *from, const char *to, const char *text) {
    m->type = type;
    if (from) strncpy(m->from_user, from, USERNAME_MAX-1); else m->from_user[0]=0;
    if (to) strncpy(m->to_user, to, USERNAME_MAX-1); else m->to_user[0]=0;
    if (text) strncpy(m->text, text, MSG_MAX_SIZE-1); else m->text[0]=0;
    m->timestamp = time(NULL);
    m->client_id = 0;
}
