#ifndef CHAT_H
#define CHAT_H

#include <pthread.h>
#include "message.h"

// Linked list node for connected clients
typedef struct client {
    int fd;                     // Socket File Descriptor
    char username[USERNAME_MAX];
    struct client *next;
} client_t;

// Function prototypes for Client Management (Server side)
void add_client(int fd, char *username);
void remove_client(int fd);
void send_to_all(message_t *msg);
void send_private(message_t *msg);
void get_client_list(char *buffer);

#endif