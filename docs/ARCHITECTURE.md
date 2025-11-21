# Architecture

- IPC1: UNIX Domain Sockets
  - Server listens on `/tmp/chat.sock`
  - Clients connect and exchange `message_t` structs

- IPC2: POSIX Message Queue (`/chat_log_mq`)
  - Server pushes every received user message to mq for logging / monitoring

- Server uses pthreads:
  - Main thread: accepts connections and spawns per-client threads
  - Admin console reads stdin for server commands (`/list`, `/kick`, `/broadcast`, `/shutdown`, `/stats`)

- Data synchronization:
  - `client_list` protected by `pthread_mutex_t list_mutex`
