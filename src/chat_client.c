#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <unistd.h>
#include "../include/ipc.h"
#include "../include/message.h"

ipc_handle_t handle;
char username[USERNAME_MAX];
int running = 1;

void *recv_thread(void *arg) {
    message_t msg;
    while (running) {
        if (ipc_recv(&handle, &msg) > 0) {
            if (msg.type == MSG_SERVER_INFO)
                printf("\n[SERVER] %s\n", msg.text);
            else if (msg.type == MSG_BROADCAST)
                printf("\n[%s] %s\n", msg.from_user, msg.text);
            else if (msg.type == MSG_PRIVATE)
                printf("\n[PRIVATE %s] %s\n", msg.from_user, msg.text);
            else if (msg.type == MSG_LIST_RESP)
                printf("\n[USERS] %s\n", msg.text);

            printf("%s> ", username); fflush(stdout);
        } else {
             // For sockets, 0 means disconnect. For MQ, it might block.
             #ifndef USE_MQ
                printf("\nServer disconnected.\n");
                exit(0);
             #endif
        }
    }
    return NULL;
}

int main(int argc, char *argv[]) {
    if (argc < 2) { printf("Usage: %s <name>\n", argv[0]); return 1; }
    strncpy(username, argv[1], USERNAME_MAX);

    ipc_client_init(&handle, username);

    // Send Join
    message_t join;
    join.type = MSG_JOIN;
    strcpy(join.from_user, username);
    ipc_send(&handle, &join);

    pthread_t tid;
    pthread_create(&tid, NULL, recv_thread, NULL);

    printf("Connected! /help for commands.\n%s> ", username);

    char buf[MSG_MAX_SIZE];
    while (running && fgets(buf, sizeof(buf), stdin)) {
        buf[strcspn(buf, "\n")] = 0;
        message_t msg;
        strcpy(msg.from_user, username);
        msg.client_pid = getpid();

        if (strncmp(buf, "/quit", 5) == 0) {
            msg.type = MSG_LEAVE;
            ipc_send(&handle, &msg);
            running = 0;
        } else if (strncmp(buf, "/list", 5) == 0) {
            msg.type = MSG_LIST_REQ;
            ipc_send(&handle, &msg);
        } else if (strncmp(buf, "/msg ", 5) == 0) {
            msg.type = MSG_PRIVATE;
            char *target = strtok(buf + 5, " ");
            char *text = strtok(NULL, "");
            if (target && text) {
                strcpy(msg.to_user, target);
                strcpy(msg.text, text);
                ipc_send(&handle, &msg);
            } else { printf("Usage: /msg <user> <text>\n"); }
        } else {
            msg.type = MSG_BROADCAST;
            strcpy(msg.text, buf);
            ipc_send(&handle, &msg);
        }
        if (running) { printf("%s> ", username); }
    }

    ipc_close(&handle);
    return 0;
}