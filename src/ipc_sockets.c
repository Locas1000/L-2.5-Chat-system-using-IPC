#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <sys/un.h>
#include "../include/ipc.h"

void ipc_server_init(ipc_handle_t *handle) {
    struct sockaddr_un addr;
    if ((handle->fd = socket(AF_UNIX, SOCK_STREAM, 0)) == -1) {
        perror("Socket error"); exit(1);
    }
    memset(&addr, 0, sizeof(addr));
    addr.sun_family = AF_UNIX;
    strncpy(addr.sun_path, SOCKET_PATH, sizeof(addr.sun_path)-1);
    unlink(SOCKET_PATH);

    if (bind(handle->fd, (struct sockaddr*)&addr, sizeof(addr)) == -1) {
        perror("Bind error"); exit(1);
    }
    if (listen(handle->fd, 10) == -1) {
        perror("Listen error"); exit(1);
    }
}

void ipc_client_init(ipc_handle_t *handle, char *username) {
    struct sockaddr_un addr;
    if ((handle->fd = socket(AF_UNIX, SOCK_STREAM, 0)) == -1) {
        perror("Socket error"); exit(1);
    }
    memset(&addr, 0, sizeof(addr));
    addr.sun_family = AF_UNIX;
    strncpy(addr.sun_path, SOCKET_PATH, sizeof(addr.sun_path)-1);

    if (connect(handle->fd, (struct sockaddr*)&addr, sizeof(addr)) == -1) {
        perror("Connect error"); exit(1);
    }
}

int ipc_accept(ipc_handle_t *server_handle, ipc_handle_t *client_handle) {
    int client_fd = accept(server_handle->fd, NULL, NULL);
    if (client_fd == -1) return 0;
    client_handle->fd = client_fd;
    return 1;
}

int ipc_send(ipc_handle_t *handle, message_t *msg) {
    return send(handle->fd, msg, sizeof(message_t), 0);
}

int ipc_recv(ipc_handle_t *handle, message_t *msg) {
    return recv(handle->fd, msg, sizeof(message_t), 0);
}

void ipc_close(ipc_handle_t *handle) {
    close(handle->fd);
}

void ipc_cleanup_server(ipc_handle_t *handle) {
    close(handle->fd);
    unlink(SOCKET_PATH);
}