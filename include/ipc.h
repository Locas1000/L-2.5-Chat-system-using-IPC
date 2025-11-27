#ifndef IPC_H
#define IPC_H

#include "message.h"

// Opaque handle to hide implementation details (Socket FD or MQ descriptor)
typedef struct {
    int fd;         // For Sockets
    long mq_desc;   // For Message Queues
    char queue_name[64]; // For Message Queues
} ipc_handle_t;

// Setup functions
void ipc_server_init(ipc_handle_t *handle);
void ipc_client_init(ipc_handle_t *handle, char *username);

// Connection functions
// Returns 1 if a new client connected, 0 otherwise
int ipc_accept(ipc_handle_t *server_handle, ipc_handle_t *client_handle);
void ipc_close(ipc_handle_t *handle);
void ipc_cleanup_server(ipc_handle_t *handle);

// Data functions
int ipc_send(ipc_handle_t *handle, message_t *msg);
int ipc_recv(ipc_handle_t *handle, message_t *msg);

#endif