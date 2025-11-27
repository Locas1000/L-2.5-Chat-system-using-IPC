#ifndef MESSAGE_H
#define MESSAGE_H

#include <time.h>
#include <sys/types.h>

#define MSG_MAX_SIZE 256
#define USERNAME_MAX 32

// Paths for IPC
#define SOCKET_PATH "/tmp/chat_sock"
#define SERVER_QUEUE "/chat_server_mq"

typedef enum {
    MSG_JOIN,           // Client join request
    MSG_LEAVE,          // Client leaving
    MSG_BROADCAST,      // Public message
    MSG_PRIVATE,        // Private message
    MSG_LIST_REQ,       // Request user list
    MSG_LIST_RESP,      // Response with user list
    MSG_ERROR,          // Error message
    MSG_SERVER_INFO     // Server notification
} message_type_t;

typedef struct {
    message_type_t type;
    char from_user[USERNAME_MAX];
    char to_user[USERNAME_MAX];
    char text[MSG_MAX_SIZE];
    pid_t client_pid;   // Needed for Message Queues to identify client
} message_t;

#endif