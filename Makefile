CC = gcc
CFLAGS = -Iinclude -Wall -g -pthread
LDFLAGS = -lrt

SRC = src
INCLUDE = include

all: chat_server chat_client

chat_server: $(SRC)/chat_server.c $(SRC)/ipc_sockets.c $(SRC)/ipc_mq.c $(SRC)/message.c $(SRC)/utils.c
	$(CC) $(CFLAGS) -o chat_server $(SRC)/chat_server.c $(SRC)/ipc_sockets.c $(SRC)/ipc_mq.c $(SRC)/message.c $(SRC)/utils.c $(LDFLAGS)

chat_client: $(SRC)/chat_client.c $(SRC)/ipc_sockets.c $(SRC)/message.c $(SRC)/utils.c
	$(CC) $(CFLAGS) -o chat_client $(SRC)/chat_client.c $(SRC)/ipc_sockets.c $(SRC)/message.c $(SRC)/utils.c $(LDFLAGS)

clean:
	rm -f chat_server chat_client
	rm -f /tmp/chat_server.log
