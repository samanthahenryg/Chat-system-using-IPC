# Multi-Client Chat System (UNIX sockets + POSIX MQ)

## Build
make

## Run server
./chat_server

Server accepts admin commands on its stdin:
  /list
  /kick <user>
  /broadcast <message>
  /shutdown
  /stats

## Run client
./chat_client <username>

Client commands:
  /help
  /users
  /msg <user> <message>
  /quit

## IPC
- UNIX domain socket: `/tmp/chat.sock`
- POSIX message queue (logs): `/chat_log_mq`

## Tests
See `tests/` scripts for convenience.

## Notes
- Requires linking with `-lrt` for POSIX mq.
- Server stores log in `/tmp/chat_server.log`.
