CC = gcc
CFLAGS = -Wall -I./include -pthread -g
LDFLAGS = -lrt

all: sockets mq

# IPC Implementation 1: Sockets
sockets:
	$(CC) $(CFLAGS) -o server_sock src/chat_server.c src/ipc_sockets.c
	$(CC) $(CFLAGS) -o client_sock src/chat_client.c src/ipc_sockets.c

# IPC Implementation 2: Message Queues
mq:
	$(CC) $(CFLAGS) -DUSE_MQ -o server_mq src/chat_server.c src/ipc_mq.c $(LDFLAGS)
	$(CC) $(CFLAGS) -DUSE_MQ -o client_mq src/chat_client.c src/ipc_mq.c $(LDFLAGS)

clean:
	rm -f server_sock client_sock server_mq client_mq
	rm -f /dev/mqueue/*