# Chat Protocol

Message struct (message_t):

- type: message_type_t (MSG_JOIN, MSG_LEAVE, MSG_BROADCAST, MSG_PRIVATE, MSG_LIST_REQUEST, MSG_LIST_RESPONSE, MSG_SERVER_CMD)
- from_user: sender username (NULL-terminated)
- to_user: recipient for private messages
- text: message text (max 256 bytes)
- timestamp: epoch time

Flow:
- Client sends MSG_JOIN with from_user to announce identity.
- Client can send MSG_BROADCAST (text) to all.
- Client can send MSG_PRIVATE with to_user and text for private.
- Client requests user list with MSG_LIST_REQUEST; server replies MSG_LIST_RESPONSE with text containing usernames separated by spaces.
- Server and clients use UNIX domain sockets for transport.
- Server logs messages into POSIX message queue `/chat_log_mq`.
