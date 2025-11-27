#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <mqueue.h>
#include <fcntl.h>
#include <sys/stat.h>
#include "../include/ipc.h"

// Helper to set attributes
void get_attr(struct mq_attr *attr) {
    attr->mq_flags = 0;
    attr->mq_maxmsg = 10;
    attr->mq_msgsize = sizeof(message_t);
    attr->mq_curmsgs = 0;
}

void ipc_server_init(ipc_handle_t *handle) {
    struct mq_attr attr;
    get_attr(&attr);
    // Create Server Queue (Read/Write)
    mq_unlink(SERVER_QUEUE); // Ensure fresh start
    handle->mq_desc = mq_open(SERVER_QUEUE, O_CREAT | O_RDWR, 0644, &attr);
    if (handle->mq_desc == (mqd_t)-1) {
        perror("Server MQ Open Failed"); exit(1);
    }
}

void ipc_client_init(ipc_handle_t *handle, char *username) {
    struct mq_attr attr;
    get_attr(&attr);

    // 1. Create unique client queue based on PID
    sprintf(handle->queue_name, "/chat_client_%d", getpid());
    mq_unlink(handle->queue_name);

    // Open Client's own queue (to receive messages)
    handle->mq_desc = mq_open(handle->queue_name, O_CREAT | O_RDWR, 0644, &attr);
    if (handle->mq_desc == (mqd_t)-1) {
        perror("Client MQ Open Failed"); exit(1);
    }

    // 2. Open Server queue (to send messages)
    // We reuse 'fd' in the struct to store the server descriptor for the client
    handle->fd = (int)mq_open(SERVER_QUEUE, O_WRONLY);
    if (handle->fd == -1) {
        perror("Cannot reach server"); exit(1);
    }
}

// In MQ, "accept" means receiving a MSG_JOIN on the server queue
// We fake a "connection" by reading the first message
int ipc_accept(ipc_handle_t *server_handle, ipc_handle_t *client_handle) {
    // This is a simplification. The server loop in chat_server.c will
    // handle the actual receive. This stub isn't strictly used in MQ mode
    // because MQ is connectionless.
    return 1;
}

int ipc_send(ipc_handle_t *handle, message_t *msg) {
    // If we are a client sending to server
    if (msg->type != MSG_LIST_RESP && msg->type != MSG_BROADCAST && msg->type != MSG_PRIVATE && msg->client_pid == 0) {
        msg->client_pid = getpid();
        return mq_send((mqd_t)handle->fd, (char*)msg, sizeof(message_t), 0);
    }

    // If we are server sending to specific client
    if (handle->mq_desc > 0) {
        return mq_send((mqd_t)handle->mq_desc, (char*)msg, sizeof(message_t), 0);
    }
    return -1;
}

int ipc_recv(ipc_handle_t *handle, message_t *msg) {
    return mq_receive((mqd_t)handle->mq_desc, (char*)msg, sizeof(message_t), NULL);
}

void ipc_close(ipc_handle_t *handle) {
    if (handle->mq_desc > 0) mq_close(handle->mq_desc);
    if (strlen(handle->queue_name) > 0) mq_unlink(handle->queue_name);
}

void ipc_cleanup_server(ipc_handle_t *handle) {
    mq_close(handle->mq_desc);
    mq_unlink(SERVER_QUEUE);
}